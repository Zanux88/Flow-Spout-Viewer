/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#pragma once

// The picture of a sender: fitted, filled or pixel for pixel, one channel at
// a time, over a checkerboard when its alpha matters, with the safe areas
// and the name over it. Drawn with OpenGL (the graphics card scales the
// picture); without it (tests, screenshots) with the CPU.

#include <QImage>
#include <QWidget>

namespace flowspout::app {

class FrameView : public QWidget {
    Q_OBJECT
public:
    enum class Fit { Fit, Fill, Actual };
    enum class Channel { Rgb, Red, Green, Blue, Alpha };

    // `output`: a full screen output, plain black around the picture and
    // nothing drawn over it.
    explicit FrameView(bool output = false, QWidget* parent = nullptr);

    void setImage(const QImage& image);
    QImage image() const { return m_image; }
    void clearImage();
    // What shows while there is no picture ("Waiting for Flow").
    void setPlaceholder(const QString& title, const QString& detail = {});

    void setFit(Fit fit);
    void setChannel(Channel channel);
    // The alpha over a checkerboard; off: the picture is opaque (many senders
    // leave their alpha at 0).
    void setChecker(bool on);
    void setSafeAreas(bool on);
    void setOverlayText(const QString& text);
    void setOverlayVisible(bool on);
    void setPicker(bool on);
    bool isOutput() const { return m_output; }
    Fit fit() const { return m_fit; }
    Channel channel() const { return m_channel; }

    // Where the picture is drawn in a widget of this size (device independent pixels).
    static QRectF placement(QSizeF image, QSizeF area, Fit fit, double devicePixelRatio);
    // The picture as shown: the channel chosen, opaque or not.
    static QImage shown(const QImage& image, Channel channel, bool alpha);

    void paintOn(QPainter& p, const QRect& area);
    void hover(const QPoint& pos);
    void leave();

signals:
    void picked(const QString& text);
    void doubleClicked();

private:
    void refresh();

    QWidget* m_surface = nullptr;
    bool m_output = false;
    QImage m_image, m_shown;
    QString m_title, m_detail;
    Fit m_fit = Fit::Fit;
    Channel m_channel = Channel::Rgb;
    bool m_checker = false;
    bool m_safe = false;
    bool m_overlay = true;
    bool m_picker = false;
    QString m_overlayText;
    QString m_pick;
};

} // namespace flowspout::app
