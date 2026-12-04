/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

// Spout 2 on Windows, through SpoutDX (DirectX 11). The SDK is compiled into
// the program (third_party/spout2, BSD licence): nothing to install.
//
// A receiver copies the sender's shared texture into two staging textures
// in turn and reads the one the GPU finished with, so it never waits for the
// copy it has just asked for (about 3 ms for 1920x1080).

#include "sender.h"

#include "SpoutDX.h"

#include <QMutex>

#include <set>
#include <string>
#include <vector>

namespace flowspout {

namespace {

class SpoutReceiver : public Receiver {
public:
    explicit SpoutReceiver(const QString& name) : m_name(name.toStdString()) {
        m_spout.OpenDirectX11();
        m_spout.SetReceiverName(m_name.c_str());
        m_info.name = name;
    }
    ~SpoutReceiver() override {
        m_spout.ReleaseReceiver();
        m_spout.CloseDirectX11();
    }

    Result receive(Frame& frame) override {
        // A format this version cannot read: say so without reading.
        unsigned int w = 0, h = 0;
        HANDLE handle = nullptr;
        DWORD format = 0;
        if (!m_spout.sendernames.GetSenderInfo(m_name.c_str(), w, h, handle, format)) return Result::NoSender;
        m_info.width = int(w);
        m_info.height = int(h);
        m_info.format = std::uint32_t(format);
        if (imageFormat(m_info.format) == QImage::Format_Invalid) return Result::Unsupported;

        if (!m_spout.ReceiveImage(m_pixels.empty() ? nullptr : m_pixels.data(), m_width, m_height, false, false)) {
            return Result::NoSender;
        }
        if (m_spout.IsUpdated()) {
            // Connected, or the sender changed size: the buffer follows it.
            m_width = m_spout.GetSenderWidth();
            m_height = m_spout.GetSenderHeight();
            m_format = std::uint32_t(m_spout.GetSenderFormat());
            m_pixels.assign(std::size_t(m_width) * m_height * 4, 0);
            return Result::NoNewFrame;
        }
        if (m_pixels.empty() || !m_spout.IsFrameNew()) return Result::NoNewFrame;
        const QImage::Format qf = imageFormat(m_format);
        if (qf == QImage::Format_Invalid) return Result::Unsupported;
        // A copy: the buffer is filled again by the next frame.
        frame.image = QImage(m_pixels.data(), int(m_width), int(m_height), int(m_width) * 4, qf).copy();
        frame.senderFrame = m_spout.GetSenderFrame();
        frame.senderFps = m_spout.GetSenderFps();
        return Result::NewFrame;
    }

    SenderInfo info() const override { return m_info; }

private:
    std::string m_name;
    spoutDX m_spout;
    SenderInfo m_info;
    std::vector<unsigned char> m_pixels;
    unsigned int m_width = 0, m_height = 0;
    std::uint32_t m_format = dxgi::Bgra8;
};

class SpoutBackend : public Backend {
public:
    SpoutBackend() {
        if (m_spout.OpenDirectX11()) {
            char adapter[256] = {}, display[256] = {};
            if (m_spout.GetAdapterInfo(adapter, display, 256)) m_adapter = QString::fromLocal8Bit(adapter);
        }
    }
    ~SpoutBackend() override { m_spout.CloseDirectX11(); }

    QString name() const override { return QStringLiteral("Spout 2.007 · DirectX 11"); }
    QString adapter() const override { return m_adapter; }

    QVector<SenderInfo> senders() override {
        QMutexLocker lock(&m_mutex);
        QVector<SenderInfo> out;
        std::set<std::string> names;
        if (!m_spout.sendernames.GetSenderNames(&names)) return out;
        for (const std::string& n : names) {
            unsigned int w = 0, h = 0;
            HANDLE handle = nullptr;
            DWORD format = 0;
            if (!m_spout.sendernames.GetSenderInfo(n.c_str(), w, h, handle, format)) continue;
            out.push_back({QString::fromLocal8Bit(n.c_str()), int(w), int(h), std::uint32_t(format)});
        }
        return out;
    }

    std::unique_ptr<Receiver> open(const QString& sender) override { return std::make_unique<SpoutReceiver>(sender); }

private:
    QMutex m_mutex;
    spoutDX m_spout;
    QString m_adapter;
};

} // namespace

std::unique_ptr<Backend> createSpoutBackend() { return std::make_unique<SpoutBackend>(); }

} // namespace flowspout
