/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#pragma once

// The look of Flow: its dark, slightly blue greys and the blue of its logo.

#include <QColor>

class QApplication;

namespace flowspout::app {

void applyTheme(QApplication& app);

namespace colors {
QColor accent();
QColor title();
QColor text();
QColor muted();
QColor faint();
QColor canvas();
QColor surface();
QColor field();
QColor border();
QColor selection();
QColor success();
QColor warning();
QColor danger();
QColor cyan();
QColor violet();
QColor logoDark();
} // namespace colors

} // namespace flowspout::app
