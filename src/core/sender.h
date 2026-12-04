/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#pragma once

// The senders of this computer and the receivers that read their pictures.
//
// On Windows the backend is Spout 2 (DirectX 11 shared textures, the SDK is
// built into the program: nothing to install). Elsewhere, and with --demo,
// a demo backend makes up a few senders so the program can be tried and its
// pictures taken.

#include <QImage>
#include <QString>
#include <QVector>

#include <cstdint>
#include <memory>

namespace flowspout {

// The texture format of a sender, as DXGI numbers it.
namespace dxgi {
constexpr std::uint32_t Unknown = 0;    // a DirectX 9 sender of Spout 2.006: BGRA
constexpr std::uint32_t Rgba32F = 2;
constexpr std::uint32_t Rgba16F = 10;
constexpr std::uint32_t Rgba16 = 11;
constexpr std::uint32_t Rgb10A2 = 24;
constexpr std::uint32_t Rgba8 = 28;
constexpr std::uint32_t Bgra8 = 87;
constexpr std::uint32_t Bgrx8 = 88;
} // namespace dxgi

// "BGRA8", "RGBA16F"...
QString formatName(std::uint32_t format);
// The picture format a received image of this texture format has, or
// QImage::Format_Invalid when this version cannot show it.
QImage::Format imageFormat(std::uint32_t format);

struct SenderInfo {
    QString name;
    int width = 0;
    int height = 0;
    std::uint32_t format = dxgi::Bgra8;
    bool operator==(const SenderInfo&) const = default;
};

struct Frame {
    QImage image;
    qint64 senderFrame = -1; // the sender's own frame counter (-1: it does not count)
    double senderFps = 0;    // the frame rate the sender says it has
};

class Receiver {
public:
    enum class Result {
        NoSender,  // the sender is not there (or has closed)
        NoNewFrame,
        NewFrame,
        Unsupported, // a texture format this version cannot read
    };
    virtual ~Receiver() = default;
    // Never waits for a frame: it says whether there was a new one.
    virtual Result receive(Frame& frame) = 0;
    virtual SenderInfo info() const = 0;
};

class Backend {
public:
    virtual ~Backend() = default;
    virtual QString name() const = 0;    // "Spout 2.007 · DirectX 11"
    virtual QString adapter() const = 0; // the graphics card the pictures are read on
    // The senders there are now. Thread safe.
    virtual QVector<SenderInfo> senders() = 0;
    // A receiver of one sender, used only on the thread that opened it.
    virtual std::unique_ptr<Receiver> open(const QString& sender) = 0;

    // Spout on Windows; the demo when asked for or elsewhere.
    static std::unique_ptr<Backend> create(bool demo);
    // `extra`: senders to pretend are there too (Flow sending to virtual screens).
    static std::unique_ptr<Backend> createDemo(const QVector<SenderInfo>& extra = {});
};

} // namespace flowspout
