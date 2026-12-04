/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#include "receiver_hub.h"

#include <QTimer>

namespace flowspout::app {

ReceiverHub::ReceiverHub(Backend* backend, QObject* parent) : QObject(parent), m_backend(backend) {
    qRegisterMetaType<flowspout::Frame>("flowspout::Frame");
}

ReceiverHub::~ReceiverHub() = default;

void ReceiverHub::start() {
    m_clock.start();
    m_timer = new QTimer(this);
    m_timer->setTimerType(Qt::PreciseTimer);
    m_timer->setInterval(2); // up to 500 looks a second at a sender in the viewer
    connect(m_timer, &QTimer::timeout, this, &ReceiverHub::poll);
    m_timer->start();
}

void ReceiverHub::stop() {
    if (m_timer) m_timer->stop();
    // The receivers close here, on the thread that opened them.
    m_slots.clear();
}

void ReceiverHub::setWanted(const QStringList& full, const QStringList& thumbs) {
    for (auto it = m_slots.begin(); it != m_slots.end();) {
        if (!full.contains(it->first) && !thumbs.contains(it->first)) it = m_slots.erase(it);
        else ++it;
    }
    for (const QString& name : full) m_slots[name].full = true;
    m_fullCount = int(full.size());
    for (const QString& name : thumbs) {
        if (!full.contains(name)) m_slots[name].full = false;
    }
}

void ReceiverHub::poll() {
    const qint64 now = m_clock.elapsed();
    for (auto it = m_slots.begin(); it != m_slots.end(); ++it) {
        Slot& s = it->second;
        const QString& name = it->first;
        if (!s.full && now < s.nextPoll) continue;
        s.nextPoll = now + 200;
        if (!s.receiver) {
            if (now < s.nextOpen) continue;
            s.nextOpen = now + 1000;
            s.receiver = m_backend->open(name);
            if (!s.receiver) {
                if (s.lastResult != int(Receiver::Result::NoSender)) {
                    s.lastResult = int(Receiver::Result::NoSender);
                    emit state(name, s.lastResult);
                }
                continue;
            }
        }
        Frame f;
        const Receiver::Result r = s.receiver->receive(f);
        // "No new frame" is not a change of state: the sender is there.
        const int st = r == Receiver::Result::NoNewFrame ? int(Receiver::Result::NewFrame) : int(r);
        if (st != s.lastResult) {
            s.lastResult = st;
            emit state(name, st);
        }
        if (r != Receiver::Result::NewFrame) continue;
        if (now - s.lastThumb >= 200) {
            s.lastThumb = now;
            emit thumbnail(name, f.image.scaledToWidth(kThumbWidth, Qt::SmoothTransformation), f.senderFps);
        }
        if (s.full && m_queued.load() < 2 + 2 * m_fullCount) {
            m_queued.fetch_add(1);
            emit frame(name, f);
        }
    }
}

} // namespace flowspout::app
