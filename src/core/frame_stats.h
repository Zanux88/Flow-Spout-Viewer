/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#pragma once

// What the stat cards show: the frame rate received, how even it is, the
// frames lost (the sender's counter jumped), and the histogram of a picture.

#include <QImage>

#include <array>
#include <deque>
#include <cstdint>

namespace flowspout {

class FrameStats {
public:
    // A frame received at `ms` (a steady clock), with the sender's counter
    // (-1 when the sender does not count).
    void add(double ms, qint64 senderFrame);
    void reset();

    double fps() const;      // frames received in the last second
    double jitterMs() const; // standard deviation of the time between frames
    qint64 dropped() const { return m_dropped; } // frames the sender made that were not received
    qint64 received() const { return m_received; }
    qint64 lastSenderFrame() const { return m_lastSender; }

private:
    std::deque<double> m_times; // the last second
    qint64 m_lastSender = -1;
    qint64 m_dropped = 0;
    qint64 m_received = 0;
};

struct Histogram {
    std::array<std::uint32_t, 256> r{}, g{}, b{}, luma{};
    std::uint32_t peak = 0; // the highest bin, for drawing
};
// Every `step` pixel of every `step` row: enough for a picture on screen.
Histogram histogram(const QImage& image, int step = 4);

} // namespace flowspout
