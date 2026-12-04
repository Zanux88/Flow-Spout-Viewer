/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

// No DirectX 11 here: the outputs draw with the CPU.

#include "gpu_view.h"

namespace flowspout::app {

GpuView* GpuView::create(const QString&, QWidget*) { return nullptr; }

} // namespace flowspout::app
