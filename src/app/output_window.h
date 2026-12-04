/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#pragma once

// A sender full screen on a monitor: black around the picture, no cursor,
// nothing over it. Esc or a double click closes it.

#include "frame_view.h"

#include <QWidget>

class QScreen;

namespace flowspout::app {

class OutputWindow : public QWidget {
    Q_OBJECT
public:
    OutputWindow(const QString& sender, QScreen* screen);
    QString sender() const { return m_sender; }
    FrameView* view() const { return m_view; }
    void moveTo(QScreen* screen);

signals:
    void closed(const QString& sender);

protected:
    void keyPressEvent(QKeyEvent* e) override;
    void closeEvent(QCloseEvent* e) override;

private:
    QString m_sender;
    FrameView* m_view;
};

} // namespace flowspout::app
