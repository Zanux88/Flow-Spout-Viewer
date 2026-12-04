/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#pragma once

// A sender out of the main window: in a window of its own (as many as you
// like, anywhere) or full screen on a monitor. Black around the picture,
// nothing over it.
//
// The picture is drawn on the graphics card when it can be (GpuView,
// DirectX 11, never read back to the CPU), else from the frames the
// receiver thread reads. With a frame rate lock the window shows a new
// picture exactly at that rate (50 fps: every 20 ms), whatever the sender's
// timing.
//
// F11 or a double click: full screen ↔ window. Esc: out of full screen
// (closes it when it was never a window). Right click: the menu.

#include "frame_view.h"

#include <QElapsedTimer>
#include <QImage>
#include <QRect>
#include <QWidget>

class QScreen;
class QTimer;

namespace flowspout::app {

class GpuView;

class OutputWindow : public QWidget {
    Q_OBJECT
public:
    // `gpu`: try the graphics card first.
    OutputWindow(const QString& sender, bool gpu);
    ~OutputWindow() override;

    QString sender() const { return m_sender; }
    bool onGpu() const { return m_gpu != nullptr; }
    bool isFull() const { return m_full; }
    // The CPU view (the picture comes from setImage()), nullptr on the GPU.
    FrameView* view() const { return m_gpu ? nullptr : m_view; }

    // Full screen on a monitor.
    void showOn(QScreen* screen);
    // In a window: where it was, or `geometry` (empty: a quarter of the main monitor).
    void showWindow(const QRect& geometry = {});
    // The window's place when it is a window.
    QRect windowGeometry() const { return m_windowRect; }
    // Where the window goes when it becomes one (Esc from full screen comes back there).
    void rememberWindow(const QRect& r) {
        m_windowRect = r;
        m_wasWindow = !r.isEmpty();
    }

    // A frame from the receiver thread (CPU only).
    void setImage(const QImage& image);
    // The frame rate lock: `fps` > 0 a new picture at that rate, 0 the
    // sender's own timing.
    void setRate(double fps);
    double rate() const { return m_rate; }
    void setFit(FrameView::Fit fit);
    // The rate the sender says it sends at (GPU: Spout's; CPU: set by the main window).
    double senderFps() const;
    void setSenderFps(double fps) { m_senderFps = fps; }
    QSize pictureSize() const;
    // Pictures shown in the last second (with a lock: the beats of the lock).
    int shownPerSecond() const { return m_shownLastSecond; }

signals:
    void closed(const QString& sender);
    // Moved, resized, into or out of full screen: worth saving.
    void placeChanged(const QString& sender);

protected:
    void keyPressEvent(QKeyEvent* e) override;
    void closeEvent(QCloseEvent* e) override;
    void contextMenuEvent(QContextMenuEvent* e) override;
    void moveEvent(QMoveEvent* e) override;
    void resizeEvent(QResizeEvent* e) override;

private:
    void toggleFull();
    void tick();
    void schedule();
    void updateTitle();
    void shown();

    QString m_sender;
    FrameView* m_view = nullptr;
    GpuView* m_gpu = nullptr;
    QTimer* m_timer = nullptr;
    QElapsedTimer m_clock;
    double m_rate = 0;
    double m_senderFps = 0;
    qint64 m_ticks = 0;     // ticks since m_tickStart
    qint64 m_tickStart = 0; // ns
    QImage m_pending;
    bool m_hasPending = false;
    bool m_full = false;
    bool m_wasWindow = false;
    bool m_placing = false;
    QRect m_windowRect;
    FrameView::Fit m_fit = FrameView::Fit::Fit;
    int m_shownThisSecond = 0, m_shownLastSecond = 0;
    qint64 m_secondStart = 0;
};

} // namespace flowspout::app
