/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#include "frame_view.h"

#include <QFontDatabase>
#include <QGuiApplication>
#include <QMouseEvent>
#include <QOpenGLWidget>
#include <QPainter>
#include <QVBoxLayout>

#include <algorithm>

namespace flowspout::app {

namespace {

// The surface the picture is painted on: OpenGL, or the CPU when there is
// no OpenGL (tests, screenshots: FSV_RASTER=1 or the offscreen platform).
template <class Base>
class Surface : public Base {
public:
    explicit Surface(FrameView* view) : m_view(view) {
        this->setMouseTracking(true);
        this->setAttribute(Qt::WA_OpaquePaintEvent);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        m_view->paintOn(p, this->rect());
    }
    void mouseMoveEvent(QMouseEvent* e) override { m_view->hover(e->position().toPoint()); }
    void leaveEvent(QEvent*) override { m_view->leave(); }
    void mouseDoubleClickEvent(QMouseEvent* e) override {
        // A double click on an output: full screen ↔ window.
        if (m_view->isOutput()) emit m_view->doubleClicked();
        Base::mouseDoubleClickEvent(e);
    }

private:
    FrameView* m_view;
};

bool useOpenGl() {
    if (qEnvironmentVariableIntValue("FSV_RASTER")) return false;
    const QString platform = QGuiApplication::platformName();
    return platform != QLatin1String("offscreen") && platform != QLatin1String("minimal");
}

void drawChecker(QPainter& p, const QRectF& r) {
    const int cell = 12;
    p.save();
    p.setClipRect(r);
    p.fillRect(r, QColor(58, 62, 70));
    for (int y = int(r.top()), row = 0; y < r.bottom(); y += cell, ++row) {
        for (int x = int(r.left()) + (row % 2) * cell; x < r.right(); x += 2 * cell) {
            p.fillRect(QRect(x, y, cell, cell), QColor(38, 41, 48));
        }
    }
    p.restore();
}

} // namespace

FrameView::FrameView(bool output, QWidget* parent) : QWidget(parent), m_output(output) {
    auto* l = new QVBoxLayout(this);
    l->setContentsMargins(0, 0, 0, 0);
    if (useOpenGl()) m_surface = new Surface<QOpenGLWidget>(this);
    else m_surface = new Surface<QWidget>(this);
    l->addWidget(m_surface);
    setMinimumSize(160, 90);
}

void FrameView::setImage(const QImage& image) {
    m_image = image;
    m_shown = shown(m_image, m_channel, m_checker);
    m_surface->update();
}

void FrameView::clearImage() {
    m_image = QImage();
    m_shown = QImage();
    m_pick.clear();
    m_surface->update();
}

void FrameView::setPlaceholder(const QString& title, const QString& detail) {
    m_title = title;
    m_detail = detail;
    m_surface->update();
}

void FrameView::setFit(Fit fit) {
    m_fit = fit;
    m_surface->update();
}

void FrameView::setChannel(Channel channel) {
    m_channel = channel;
    refresh();
}

void FrameView::setChecker(bool on) {
    m_checker = on;
    refresh();
}

void FrameView::setSafeAreas(bool on) {
    m_safe = on;
    m_surface->update();
}

void FrameView::setOverlayText(const QString& text) {
    if (text == m_overlayText) return;
    m_overlayText = text;
    if (m_overlay) m_surface->update();
}

void FrameView::setOverlayVisible(bool on) {
    m_overlay = on;
    m_surface->update();
}

void FrameView::setPicker(bool on) {
    m_picker = on;
    m_pick.clear();
    m_surface->update();
}

void FrameView::refresh() {
    m_shown = shown(m_image, m_channel, m_checker);
    m_surface->update();
}

QRectF FrameView::placement(QSizeF image, QSizeF area, Fit fit, double dpr) {
    if (image.isEmpty() || area.isEmpty()) return {};
    double scale = 1;
    switch (fit) {
    case Fit::Fit: scale = std::min(area.width() / image.width(), area.height() / image.height()); break;
    case Fit::Fill: scale = std::max(area.width() / image.width(), area.height() / image.height()); break;
    case Fit::Actual: scale = 1.0 / std::max(1.0, dpr); break;
    }
    const QSizeF s = image * scale;
    return {(area.width() - s.width()) / 2, (area.height() - s.height()) / 2, s.width(), s.height()};
}

QImage FrameView::shown(const QImage& image, Channel channel, bool alpha) {
    if (image.isNull()) return {};
    if (channel == Channel::Rgb) {
        if (alpha) return image;
        // The same pixels read as opaque: no copy.
        QImage::Format opaque = QImage::Format_Invalid;
        switch (image.format()) {
        case QImage::Format_ARGB32:
        case QImage::Format_ARGB32_Premultiplied: opaque = QImage::Format_RGB32; break;
        case QImage::Format_RGBA8888:
        case QImage::Format_RGBA8888_Premultiplied: opaque = QImage::Format_RGBX8888; break;
        case QImage::Format_A2BGR30_Premultiplied: opaque = QImage::Format_BGR30; break;
        default: return image;
        }
        return QImage(image.constBits(), image.width(), image.height(), int(image.bytesPerLine()), opaque);
    }
    const QImage src = image.convertToFormat(QImage::Format_ARGB32);
    QImage out(src.size(), QImage::Format_Grayscale8);
    for (int y = 0; y < src.height(); ++y) {
        const QRgb* in = reinterpret_cast<const QRgb*>(src.constScanLine(y));
        uchar* o = out.scanLine(y);
        for (int x = 0; x < src.width(); ++x) {
            const QRgb v = in[x];
            switch (channel) {
            case Channel::Red: o[x] = uchar(qRed(v)); break;
            case Channel::Green: o[x] = uchar(qGreen(v)); break;
            case Channel::Blue: o[x] = uchar(qBlue(v)); break;
            default: o[x] = uchar(qAlpha(v)); break;
            }
        }
    }
    return out;
}

void FrameView::paintOn(QPainter& p, const QRect& area) {
    p.fillRect(area, m_output ? Qt::black : QColor(7, 8, 10));
    p.setRenderHint(QPainter::SmoothPixmapTransform, m_fit != Fit::Actual);
    if (m_shown.isNull()) {
        if (m_title.isEmpty()) return;
        p.setRenderHint(QPainter::Antialiasing);
        QFont f = font();
        f.setPointSizeF(f.pointSizeF() * (m_output ? 2.0 : 1.35));
        f.setBold(true);
        p.setFont(f);
        p.setPen(m_output ? QColor(80, 86, 98) : QColor(152, 160, 174));
        const QRect top(area.left(), area.center().y() - 40, area.width(), 36);
        p.drawText(top, Qt::AlignHCenter | Qt::AlignBottom, m_title);
        f.setBold(false);
        f.setPointSizeF(font().pointSizeF() * (m_output ? 1.4 : 1.0));
        p.setFont(f);
        p.setPen(m_output ? QColor(60, 65, 75) : QColor(92, 99, 112));
        p.drawText(QRect(area.left() + 20, area.center().y(), area.width() - 40, 80), Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap,
                   m_detail);
        return;
    }
    const QRectF r = placement(m_shown.size(), area.size(), m_fit, devicePixelRatioF()).translated(area.topLeft());
    if (m_checker && m_channel == Channel::Rgb) drawChecker(p, r.intersected(QRectF(area)));
    p.drawImage(r, m_shown);
    if (m_output) return;

    if (m_safe) {
        // Action safe 93 %, title safe 90 % (SMPTE ST 2046-1 for HD).
        p.setRenderHint(QPainter::Antialiasing, false);
        QPen pen(QColor(255, 255, 255, 110), 1, Qt::DashLine);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        p.drawRect(r.adjusted(r.width() * 0.035, r.height() * 0.035, -r.width() * 0.035, -r.height() * 0.035));
        pen.setColor(QColor(255, 255, 255, 70));
        p.setPen(pen);
        p.drawRect(r.adjusted(r.width() * 0.05, r.height() * 0.05, -r.width() * 0.05, -r.height() * 0.05));
        p.drawLine(QPointF(r.center().x() - 10, r.center().y()), QPointF(r.center().x() + 10, r.center().y()));
        p.drawLine(QPointF(r.center().x(), r.center().y() - 10), QPointF(r.center().x(), r.center().y() + 10));
    }
    const QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    auto label = [&](const QString& text, Qt::Alignment where) {
        p.setFont(mono);
        const QFontMetrics fm(mono);
        QRect box = fm.boundingRect(QRect(0, 0, 2000, 400), Qt::AlignLeft | Qt::AlignTop, text).adjusted(-9, -6, 9, 6);
        const QRect in = area.adjusted(10, 10, -10, -10);
        if (where & Qt::AlignRight) box.moveRight(in.right());
        else box.moveLeft(in.left());
        if (where & Qt::AlignBottom) box.moveBottom(in.bottom());
        else box.moveTop(in.top());
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 150));
        p.drawRoundedRect(box, 6, 6);
        p.setPen(QColor(231, 234, 240));
        p.drawText(box.adjusted(9, 6, -9, -6), Qt::AlignLeft | Qt::AlignTop, text);
    };
    if (m_overlay && !m_overlayText.isEmpty()) label(m_overlayText, Qt::AlignLeft | Qt::AlignTop);
    if (m_picker && !m_pick.isEmpty()) label(m_pick, Qt::AlignRight | Qt::AlignBottom);
}

void FrameView::hover(const QPoint& pos) {
    if (!m_picker || m_image.isNull()) return;
    const QRectF r = placement(m_image.size(), m_surface->size(), m_fit, devicePixelRatioF());
    if (!r.contains(pos)) {
        leave();
        return;
    }
    const int x = std::clamp(int((pos.x() - r.left()) * m_image.width() / r.width()), 0, m_image.width() - 1);
    const int y = std::clamp(int((pos.y() - r.top()) * m_image.height() / r.height()), 0, m_image.height() - 1);
    const QColor c = m_image.pixelColor(x, y);
    m_pick = QStringLiteral("x %1 · y %2 · RGBA %3 %4 %5 %6")
                 .arg(x)
                 .arg(y)
                 .arg(c.red())
                 .arg(c.green())
                 .arg(c.blue())
                 .arg(c.alpha());
    emit picked(m_pick);
    m_surface->update();
}

void FrameView::leave() {
    if (m_pick.isEmpty()) return;
    m_pick.clear();
    emit picked(QString());
    m_surface->update();
}

} // namespace flowspout::app
