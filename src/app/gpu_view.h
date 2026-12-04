/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#pragma once

// A sender drawn on the graphics card only (Windows, DirectX 11): the
// sender's shared texture is copied on the GPU and drawn into the window
// with a swap chain, never read back to the CPU. Used by the outputs (the
// windows and the full screens); the viewer in the main window still reads
// the picture for the histogram and the pixel picker.

#include <QSize>
#include <QWidget>

namespace flowspout::app {

class GpuView : public QWidget {
    Q_OBJECT
public:
    // nullptr where there is no DirectX 11 (not Windows, no graphics card,
    // the offscreen platform of the tests): the caller uses the CPU instead.
    static GpuView* create(const QString& sender, QWidget* parent = nullptr);

    // Receives and draws. `onlyIfNew`: does nothing when the sender has no
    // new frame (no lock: the picture follows the sender). Returns whether
    // a new frame was drawn.
    virtual bool render(bool onlyIfNew) = 0;
    virtual bool connected() const = 0;
    virtual QSize senderSize() const = 0;
    virtual double senderFps() const = 0;
    // 0 fit, 1 fill, 2 pixel for pixel (FrameView::Fit).
    void setFit(int fit) {
        m_fit = fit;
        render(false);
    }
    QString adapter() const { return m_adapter; }

signals:
    void doubleClicked();

protected:
    explicit GpuView(QWidget* parent) : QWidget(parent) {}
    int m_fit = 0;
    QString m_adapter;
};

} // namespace flowspout::app
