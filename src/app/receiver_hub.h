/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#pragma once

// Reads the senders on a thread of its own, so the window never waits for
// the graphics card. The senders on screen (the one in the viewer, the
// virtual screens shown full screen) are read at every new frame; the others
// five times a second, for their thumbnails.

#include "sender.h"

#include <QElapsedTimer>
#include <QHash>
#include <QImage>
#include <QObject>
#include <QStringList>

#include <atomic>
#include <map>
#include <memory>

class QTimer;

namespace flowspout::app {

class ReceiverHub : public QObject {
    Q_OBJECT
public:
    explicit ReceiverHub(Backend* backend, QObject* parent = nullptr);
    ~ReceiverHub() override;

    static constexpr int kThumbWidth = 224;
    // The window took a frame: the hub sends frames only while the window
    // keeps up, so a slow window drops frames instead of piling them up.
    void ack() { m_queued.fetch_sub(1); }

public slots:
    void start();
    void stop();
    // `full`: every frame; `thumbs`: a thumbnail five times a second.
    void setWanted(const QStringList& full, const QStringList& thumbs);

signals:
    void frame(const QString& sender, const flowspout::Frame& frame);
    void thumbnail(const QString& sender, const QImage& image, double senderFps);
    // Receiver::Result, when it changes: there, gone, not readable.
    void state(const QString& sender, int result);

private:
    void poll();

    struct Slot {
        std::unique_ptr<Receiver> receiver;
        bool full = false;
        qint64 nextPoll = 0;
        qint64 nextOpen = 0;
        qint64 lastThumb = -1'000'000;
        int lastResult = -1;
    };
    Backend* m_backend;
    std::map<QString, Slot> m_slots;
    QTimer* m_timer = nullptr;
    QElapsedTimer m_clock;
    std::atomic<int> m_queued{0};
    int m_fullCount = 0;
};

} // namespace flowspout::app

Q_DECLARE_METATYPE(flowspout::Frame)
