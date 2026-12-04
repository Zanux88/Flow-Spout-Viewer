/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

// The demo: a few made-up senders with moving pictures, for trying the
// program without Spout and for the pictures of the documentation.

#include "sender.h"

#include <QElapsedTimer>
#include <QFont>
#include <QLinearGradient>
#include <QMutex>
#include <QPainter>
#include <QRadialGradient>

#include <cmath>

namespace flowspout {

namespace {

struct DemoSender {
    SenderInfo info;
    double fps = 60;
    int style = 0;
};

QImage drawDemo(const DemoSender& s, double t) {
    QImage img(s.info.width, s.info.height, QImage::Format_ARGB32);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    const double w = s.info.width, h = s.info.height;
    switch (s.style) {
    case 0: { // Flow's colours, a light moving across
        img.fill(QColor(11, 16, 32));
        QRadialGradient g(QPointF(w * (0.35 + 0.1 * std::sin(t * 0.7)), h * 0.45), w * 0.45);
        g.setColorAt(0, QColor(34, 211, 238));
        g.setColorAt(0.45, QColor(30, 64, 175));
        g.setColorAt(1, QColor(11, 16, 32));
        p.fillRect(img.rect(), g);
        QRadialGradient ball(QPointF(w * 0.72, h * (0.42 + 0.04 * std::sin(t * 1.3))), h * 0.24);
        ball.setColorAt(0, QColor(196, 181, 253));
        ball.setColorAt(0.6, QColor(124, 58, 237));
        ball.setColorAt(1, QColor(46, 16, 101));
        p.setBrush(ball);
        p.setPen(Qt::NoPen);
        p.drawEllipse(ball.center(), h * 0.24, h * 0.24);
        QFont f(QStringLiteral("Inter"));
        f.setPixelSize(int(h * 0.11));
        f.setBold(true);
        f.setLetterSpacing(QFont::AbsoluteSpacing, h * 0.015);
        p.setFont(f);
        p.setPen(QColor(255, 255, 255, 235));
        p.drawText(QRectF(0, h * 0.68, w, h * 0.2), Qt::AlignCenter, s.info.name.section(QStringLiteral(" · "), -1).toUpper());
        break;
    }
    case 1: { // colour bars and a moving line
        const QColor bars[] = {Qt::white, Qt::yellow, Qt::cyan, Qt::green, Qt::magenta, Qt::red, Qt::blue, Qt::black};
        for (int i = 0; i < 8; ++i) p.fillRect(QRectF(w * i / 8, 0, w / 8 + 1, h * 0.75), bars[i]);
        QLinearGradient ramp(0, 0, w, 0);
        ramp.setColorAt(0, Qt::black);
        ramp.setColorAt(1, Qt::white);
        p.fillRect(QRectF(0, h * 0.75, w, h * 0.25), ramp);
        const double x = std::fmod(t * 0.25, 1.0) * w;
        p.fillRect(QRectF(x, 0, w * 0.004, h), QColor(255, 255, 255, 200));
        break;
    }
    default: { // a turning conic gradient, half transparent at the edges
        img.fill(Qt::transparent);
        QConicalGradient g(QPointF(w / 2, h / 2), std::fmod(t * 40, 360));
        g.setColorAt(0, QColor(14, 165, 233));
        g.setColorAt(0.33, QColor(34, 211, 238));
        g.setColorAt(0.66, QColor(167, 139, 250));
        g.setColorAt(1, QColor(14, 165, 233));
        p.setBrush(g);
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(QRectF(w * 0.08, h * 0.08, w * 0.84, h * 0.84), h * 0.1, h * 0.1);
        break;
    }
    }
    return img;
}

class DemoReceiver : public Receiver {
public:
    explicit DemoReceiver(DemoSender s) : m_sender(std::move(s)) { m_clock.start(); }
    Result receive(Frame& frame) override {
        const double t = m_clock.nsecsElapsed() / 1e9;
        const qint64 n = qint64(t * m_sender.fps);
        if (n == m_last) return Result::NoNewFrame;
        m_last = n;
        frame.image = drawDemo(m_sender, t);
        frame.senderFrame = n;
        frame.senderFps = m_sender.fps;
        return Result::NewFrame;
    }
    SenderInfo info() const override { return m_sender.info; }

private:
    DemoSender m_sender;
    QElapsedTimer m_clock;
    qint64 m_last = -1;
};

class DemoBackend : public Backend {
public:
    explicit DemoBackend(const QVector<SenderInfo>& extra) {
        for (const SenderInfo& s : extra) m_senders.push_back({s, 60, 0});
        m_senders.push_back({{QStringLiteral("Flow · Output 1"), 1920, 1080, dxgi::Bgra8}, 60, 0});
        m_senders.push_back({{QStringLiteral("TouchDesigner · bars"), 1280, 720, dxgi::Rgba8}, 29.97, 1});
        m_senders.push_back({{QStringLiteral("Resolume Arena"), 1280, 720, dxgi::Bgra8}, 50, 2});
    }
    QString name() const override { return QStringLiteral("Demo senders"); }
    QString adapter() const override { return {}; }
    QVector<SenderInfo> senders() override {
        QMutexLocker lock(&m_mutex);
        QVector<SenderInfo> out;
        for (const auto& s : m_senders) out.push_back(s.info);
        return out;
    }
    std::unique_ptr<Receiver> open(const QString& sender) override {
        QMutexLocker lock(&m_mutex);
        for (const auto& s : m_senders) {
            if (s.info.name == sender) return std::make_unique<DemoReceiver>(s);
        }
        return nullptr;
    }

private:
    QMutex m_mutex;
    QVector<DemoSender> m_senders;
};

} // namespace

std::unique_ptr<Backend> Backend::createDemo(const QVector<SenderInfo>& extra) {
    return std::make_unique<DemoBackend>(extra);
}

} // namespace flowspout
