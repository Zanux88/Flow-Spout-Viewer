/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#include "frame_stats.h"

#include <algorithm>
#include <cmath>

namespace flowspout {

void FrameStats::add(double ms, qint64 senderFrame) {
    m_times.push_back(ms);
    while (!m_times.empty() && m_times.front() < ms - 1000.0) m_times.pop_front();
    ++m_received;
    if (senderFrame >= 0 && m_lastSender >= 0 && senderFrame > m_lastSender + 1) {
        m_dropped += senderFrame - m_lastSender - 1;
    }
    // A sender that starts again from 0 is not a loss.
    if (senderFrame >= 0) m_lastSender = senderFrame;
}

void FrameStats::reset() { *this = FrameStats(); }

double FrameStats::fps() const {
    if (m_times.size() < 2) return 0;
    const double span = m_times.back() - m_times.front();
    return span > 0 ? (double(m_times.size()) - 1) * 1000.0 / span : 0;
}

double FrameStats::jitterMs() const {
    if (m_times.size() < 3) return 0;
    double sum = 0, sum2 = 0;
    int n = 0;
    for (std::size_t i = 1; i < m_times.size(); ++i) {
        const double d = m_times[i] - m_times[i - 1];
        sum += d;
        sum2 += d * d;
        ++n;
    }
    const double mean = sum / n;
    return std::sqrt(std::max(0.0, sum2 / n - mean * mean));
}

Histogram histogram(const QImage& source, int step) {
    Histogram h;
    if (source.isNull()) return h;
    step = std::max(1, step);
    const QImage img = source.format() == QImage::Format_ARGB32 || source.format() == QImage::Format_RGB32
                           ? source
                           : source.convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < img.height(); y += step) {
        const QRgb* line = reinterpret_cast<const QRgb*>(img.constScanLine(y));
        for (int x = 0; x < img.width(); x += step) {
            const QRgb p = line[x];
            const int r = qRed(p), g = qGreen(p), b = qBlue(p);
            ++h.r[r];
            ++h.g[g];
            ++h.b[b];
            ++h.luma[(r * 54 + g * 183 + b * 19) >> 8]; // Rec. 709
        }
    }
    for (int i = 0; i < 256; ++i) h.peak = std::max({h.peak, h.r[i], h.g[i], h.b[i]});
    return h;
}

} // namespace flowspout
