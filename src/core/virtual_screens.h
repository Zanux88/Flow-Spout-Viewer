/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#pragma once

// The virtual screens: screens that exist only in Flow Spout Viewer. Flow
// lists them among its outputs (Output > Spout · virtual screen) and sends
// its picture to them as a Spout sender with the screen's name and size; the
// viewer shows it in its window or full screen on a monitor.
//
// The list is shared with Flow through a JSON file of the user:
//   %LOCALAPPDATA%\Flow Spout Viewer\virtual-screens.json
//   { "version": 1,
//     "screens": [ { "name": "Virtual Screen 1", "width": 1920, "height": 1080, "fps": 50 } ] }
// Flow reads "name", "width" and "height" (and may read "fps"); the rest is the viewer's.

#include <QRect>
#include <QString>
#include <QVector>

namespace flowspout {

struct VirtualScreen {
    QString name = QStringLiteral("Virtual Screen 1"); // also the name of the Spout sender Flow makes
    int width = 1920;
    int height = 1080;
    // The frame rate the screen shows its picture at: 0 = the rate Flow
    // sends (the sender's own rate, rounded to the nearest video rate).
    double fps = 0;
    // Full screen on a monitor: its name (QScreen::name()), "" = in the viewer only.
    QString monitor;
    bool fullscreen = false;
    // In a window of its own, where it was (empty: not in a window).
    bool windowed = false;
    QRect window;
    bool operator==(const VirtualScreen&) const = default;
};

namespace screens {

// %LOCALAPPDATA%\Flow Spout Viewer\virtual-screens.json (Windows),
// ~/.local/share/Flow Spout Viewer/virtual-screens.json elsewhere.
QString defaultPath();
QVector<VirtualScreen> load(const QString& path, QString* error = nullptr);
bool save(const QString& path, const QVector<VirtualScreen>& list, QString* error = nullptr);
// "Virtual Screen 3": the first free number.
QString freeName(const QVector<VirtualScreen>& list, const QString& base = QStringLiteral("Virtual Screen"));
// The video frame rates a screen can be locked to.
const QVector<double>& standardRates();
// The rate a screen shows its picture at: `setting` when it is set, else the
// sender's rate snapped to the nearest standard rate (within 2 %), else the
// sender's rate as it is; 0 when neither is known (no lock).
double lockedRate(double setting, double senderFps);

// A name Spout and the file can keep: trimmed, at most 255 characters,
// without the characters Windows names cannot have.
QString cleanName(const QString& name);

} // namespace screens

} // namespace flowspout
