/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#include "sender.h"

namespace flowspout {

QString formatName(std::uint32_t format) {
    switch (format) {
    case dxgi::Unknown: return QStringLiteral("BGRA8 · DX9");
    case dxgi::Bgra8: return QStringLiteral("BGRA8");
    case dxgi::Bgrx8: return QStringLiteral("BGRX8");
    case dxgi::Rgba8: return QStringLiteral("RGBA8");
    case dxgi::Rgb10A2: return QStringLiteral("RGB10A2");
    case dxgi::Rgba16: return QStringLiteral("RGBA16");
    case dxgi::Rgba16F: return QStringLiteral("RGBA16F");
    case dxgi::Rgba32F: return QStringLiteral("RGBA32F");
    default: return QStringLiteral("DXGI %1").arg(format);
    }
}

QImage::Format imageFormat(std::uint32_t format) {
    switch (format) {
    // BGRA in memory is ARGB32 on a little-endian computer.
    case dxgi::Unknown:
    case dxgi::Bgra8: return QImage::Format_ARGB32;
    case dxgi::Bgrx8: return QImage::Format_RGB32;
    case dxgi::Rgba8: return QImage::Format_RGBA8888;
    // R in the low 10 bits, then G, B and 2 bits of alpha.
    case dxgi::Rgb10A2: return QImage::Format_A2BGR30_Premultiplied;
    default: return QImage::Format_Invalid;
    }
}

std::unique_ptr<Backend> createSpoutBackend(); // backend_spout.cpp (Windows)

std::unique_ptr<Backend> Backend::create(bool demo) {
#ifdef _WIN32
    if (!demo) return createSpoutBackend();
#else
    (void)demo;
#endif
    return createDemo();
}

} // namespace flowspout
