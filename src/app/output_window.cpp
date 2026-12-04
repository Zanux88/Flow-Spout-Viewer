/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#include "output_window.h"

#include <QCloseEvent>
#include <QKeyEvent>
#include <QScreen>
#include <QVBoxLayout>

namespace flowspout::app {

OutputWindow::OutputWindow(const QString& sender, QScreen* screen) : QWidget(nullptr), m_sender(sender) {
    setWindowTitle(QStringLiteral("%1 · Flow Spout Viewer").arg(sender));
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    auto* l = new QVBoxLayout(this);
    l->setContentsMargins(0, 0, 0, 0);
    m_view = new FrameView(true);
    m_view->setPlaceholder(sender, tr("waiting for a picture"));
    l->addWidget(m_view);
    setCursor(Qt::BlankCursor);
    m_view->setCursor(Qt::BlankCursor);
    moveTo(screen);
}

void OutputWindow::moveTo(QScreen* screen) {
    if (!screen) return;
    if (isFullScreen()) showNormal();
    setScreen(screen);
    setGeometry(screen->geometry());
    showFullScreen();
}

void OutputWindow::keyPressEvent(QKeyEvent* e) {
    if (e->key() == Qt::Key_Escape) close();
    else QWidget::keyPressEvent(e);
}

void OutputWindow::closeEvent(QCloseEvent* e) {
    emit closed(m_sender);
    QWidget::closeEvent(e);
}

} // namespace flowspout::app
