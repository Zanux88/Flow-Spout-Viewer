/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#include "output_window.h"

#include "gpu_view.h"

#include <QActionGroup>
#include <QCloseEvent>
#include <QContextMenuEvent>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QMenu>
#include <QScreen>
#include <QTimer>
#include <QRegularExpression>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace flowspout::app {

namespace {

QString rateText(double fps) {
    if (fps <= 0) return {};
    return std::abs(fps - std::round(fps)) < 0.001 ? QString::number(int(std::round(fps))) : QString::number(fps, 'f', 3).remove(QRegularExpression(QStringLiteral("0+$")));
}

} // namespace

OutputWindow::OutputWindow(const QString& sender, bool gpu) : QWidget(nullptr), m_sender(sender) {
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowFlags(Qt::Window);
    setWindowIcon(QIcon(QStringLiteral(":/fsv/flow-spout-viewer-icona-256.png")));
    setStyleSheet(QStringLiteral("background: black;"));
    auto* l = new QVBoxLayout(this);
    l->setContentsMargins(0, 0, 0, 0);
    if (gpu) m_gpu = GpuView::create(sender, this);
    if (m_gpu) {
        l->addWidget(m_gpu);
        connect(m_gpu, &GpuView::doubleClicked, this, &OutputWindow::toggleFull);
    } else {
        m_view = new FrameView(true);
        m_view->setPlaceholder(sender, tr("waiting for a picture"));
        connect(m_view, &FrameView::doubleClicked, this, &OutputWindow::toggleFull);
        l->addWidget(m_view);
    }
    m_clock.start();
    m_timer = new QTimer(this);
    m_timer->setTimerType(Qt::PreciseTimer);
    m_timer->setSingleShot(true);
    connect(m_timer, &QTimer::timeout, this, &OutputWindow::tick);
    auto* title = new QTimer(this);
    connect(title, &QTimer::timeout, this, &OutputWindow::updateTitle);
    title->start(1000);
    resize(960, 540);
    updateTitle();
    schedule();
}

OutputWindow::~OutputWindow() = default;

void OutputWindow::showOn(QScreen* screen) {
    if (!screen) screen = QGuiApplication::primaryScreen();
    m_placing = true;
    if (!m_full && isVisible()) m_wasWindow = true;
    if (isFullScreen()) showNormal();
    setScreen(screen);
    setGeometry(screen->geometry());
    showFullScreen();
    setCursor(Qt::BlankCursor);
    m_full = true;
    m_placing = false;
    emit placeChanged(m_sender);
}

void OutputWindow::showWindow(const QRect& geometry) {
    m_placing = true;
    if (isFullScreen()) showNormal();
    unsetCursor();
    QRect r = geometry.isEmpty() ? m_windowRect : geometry;
    if (r.isEmpty()) {
        const QRect avail = QGuiApplication::primaryScreen()->availableGeometry();
        r = QRect(0, 0, avail.width() / 2, avail.width() / 2 * 9 / 16);
        r.moveCenter(avail.center());
    }
    // Not lost on a monitor that is not there any more.
    bool seen = false;
    for (QScreen* s : QGuiApplication::screens()) seen = seen || s->availableGeometry().intersects(r);
    if (!seen) r.moveCenter(QGuiApplication::primaryScreen()->availableGeometry().center());
    setGeometry(r);
    show();
    raise();
    m_windowRect = r;
    m_full = false;
    m_wasWindow = true;
    m_placing = false;
    emit placeChanged(m_sender);
}

void OutputWindow::toggleFull() {
    if (m_full) showWindow();
    else showOn(screen());
}

void OutputWindow::setImage(const QImage& image) {
    if (m_gpu) return;
    if (m_rate > 0) {
        m_pending = image;
        m_hasPending = true;
    } else {
        m_view->setImage(image);
        shown();
    }
}

void OutputWindow::setRate(double fps) {
    if (std::abs(fps - m_rate) < 1e-6) return;
    m_rate = fps;
    m_ticks = 0;
    m_tickStart = m_clock.nsecsElapsed();
    updateTitle();
    schedule();
}

void OutputWindow::setFit(FrameView::Fit fit) {
    m_fit = fit;
    if (m_gpu) m_gpu->setFit(int(fit));
    else m_view->setFit(fit);
}

double OutputWindow::senderFps() const { return m_gpu ? m_gpu->senderFps() : m_senderFps; }

QSize OutputWindow::pictureSize() const {
    if (m_gpu) return m_gpu->senderSize();
    return m_view->image().size();
}

void OutputWindow::schedule() {
    if (m_rate > 0) {
        const qint64 period = qint64(1e9 / m_rate);
        const qint64 now = m_clock.nsecsElapsed();
        qint64 next = m_tickStart + (m_ticks + 1) * period;
        if (now - next > 2 * period) {
            // Far behind (the window was busy, the computer asleep): start again from now.
            m_tickStart = now;
            m_ticks = 0;
            next = now + period;
        }
        m_timer->start(int(std::max<qint64>(0, (next - now) / 1'000'000)));
    } else if (m_gpu) {
        m_timer->start(2); // follows the sender: a look every 2 ms
    } else {
        m_timer->stop(); // the frames come with setImage()
    }
}

void OutputWindow::tick() {
    if (m_rate > 0) {
        ++m_ticks;
        if (m_gpu) {
            m_gpu->render(false);
            shown();
        } else {
            // A new picture when there is one; either way this was a beat of the lock.
            if (m_hasPending) {
                m_view->setImage(m_pending);
                m_hasPending = false;
            }
            shown();
        }
    } else if (m_gpu) {
        if (m_gpu->render(true)) shown();
    }
    schedule();
}

void OutputWindow::shown() {
    const qint64 now = m_clock.elapsed();
    if (now - m_secondStart >= 1000) {
        m_shownLastSecond = m_shownThisSecond;
        m_shownThisSecond = 0;
        m_secondStart = now;
    }
    ++m_shownThisSecond;
}

void OutputWindow::updateTitle() {
    if (m_clock.elapsed() - m_secondStart > 1500) m_shownLastSecond = 0; // nothing shown lately
    QStringList parts{m_sender};
    const QSize s = pictureSize();
    if (!s.isEmpty()) parts << QStringLiteral("%1 × %2").arg(s.width()).arg(s.height());
    parts << (m_rate > 0 ? tr("locked %1 fps").arg(rateText(m_rate)) : tr("%1 fps").arg(m_shownLastSecond));
    parts << (m_gpu ? tr("GPU") : tr("CPU"));
    setWindowTitle(parts.join(QStringLiteral(" · ")) + QStringLiteral(" — Flow Spout Viewer"));
}

void OutputWindow::keyPressEvent(QKeyEvent* e) {
    if (e->key() == Qt::Key_Escape && m_full) {
        if (m_wasWindow) showWindow();
        else close();
    } else if (e->key() == Qt::Key_F11) {
        toggleFull();
    } else {
        QWidget::keyPressEvent(e);
    }
}

void OutputWindow::contextMenuEvent(QContextMenuEvent* e) {
    QMenu menu(this);
    auto* fits = new QActionGroup(&menu);
    const QStringList names = {tr("Fit"), tr("Fill"), tr("Pixel for pixel (1:1)")};
    for (int i = 0; i < names.size(); ++i) {
        QAction* a = menu.addAction(names[i], this, [this, i] { setFit(FrameView::Fit(i)); });
        a->setCheckable(true);
        a->setChecked(int(m_fit) == i);
        fits->addAction(a);
    }
    menu.addSeparator();
    QMenu* full = menu.addMenu(tr("Full screen on"));
    const auto list = QGuiApplication::screens();
    for (int i = 0; i < list.size(); ++i) {
        QScreen* sc = list[i];
        const QSize px = sc->size() * sc->devicePixelRatio();
        full->addAction(tr("Monitor %1 · %2 × %3").arg(i + 1).arg(px.width()).arg(px.height()), this, [this, sc] { showOn(sc); });
    }
    if (m_full) menu.addAction(tr("Back to a window (Esc)"), this, [this] { showWindow(); });
    else {
        QAction* top = menu.addAction(tr("Always on top"), this, [this](bool on) {
            const QRect r = geometry();
            setWindowFlag(Qt::WindowStaysOnTopHint, on);
            setGeometry(r);
            show();
        });
        top->setCheckable(true);
        top->setChecked(windowFlags().testFlag(Qt::WindowStaysOnTopHint));
    }
    menu.addSeparator();
    menu.addAction(tr("Close"), this, &QWidget::close);
    menu.exec(e->globalPos());
}

void OutputWindow::moveEvent(QMoveEvent* e) {
    QWidget::moveEvent(e);
    if (!m_full && !m_placing && isVisible() && !isFullScreen()) {
        m_windowRect = geometry();
        emit placeChanged(m_sender);
    }
}

void OutputWindow::resizeEvent(QResizeEvent* e) {
    QWidget::resizeEvent(e);
    if (!m_full && !m_placing && isVisible() && !isFullScreen()) {
        m_windowRect = geometry();
        emit placeChanged(m_sender);
    }
}

void OutputWindow::closeEvent(QCloseEvent* e) {
    m_timer->stop();
    emit closed(m_sender);
    QWidget::closeEvent(e);
}

} // namespace flowspout::app
