/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#include "virtual_screens.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>

namespace flowspout::screens {

QString defaultPath() {
    // GenericDataLocation: %LOCALAPPDATA% on Windows, the same folder for Flow.
    const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    return base + QStringLiteral("/Flow Spout Viewer/virtual-screens.json");
}

QString cleanName(const QString& name) {
    QString out;
    for (const QChar c : name) {
        if (c.unicode() < 32 || QStringLiteral("\\/:*?\"<>|").contains(c)) continue;
        out += c;
    }
    out = out.simplified();
    if (out.size() > 255) out.truncate(255);
    return out;
}

QString freeName(const QVector<VirtualScreen>& list, const QString& base) {
    for (int n = 1;; ++n) {
        const QString name = QStringLiteral("%1 %2").arg(base).arg(n);
        const bool used = std::any_of(list.begin(), list.end(),
                                      [&](const VirtualScreen& s) { return s.name.compare(name, Qt::CaseInsensitive) == 0; });
        if (!used) return name;
    }
}

QVector<VirtualScreen> load(const QString& path, QString* error) {
    QVector<VirtualScreen> out;
    QFile f(path);
    if (!f.exists()) return out;
    if (!f.open(QIODevice::ReadOnly)) {
        if (error) *error = f.errorString();
        return out;
    }
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject()) {
        if (error) *error = pe.errorString();
        return out;
    }
    for (const QJsonValue& v : doc.object().value(QStringLiteral("screens")).toArray()) {
        const QJsonObject o = v.toObject();
        VirtualScreen s;
        s.name = cleanName(o.value(QStringLiteral("name")).toString());
        if (s.name.isEmpty()) continue;
        if (std::any_of(out.begin(), out.end(), [&](const VirtualScreen& x) { return x.name.compare(s.name, Qt::CaseInsensitive) == 0; }))
            continue; // two screens cannot share a Spout name
        s.width = std::clamp(o.value(QStringLiteral("width")).toInt(1920), 16, 16384);
        s.height = std::clamp(o.value(QStringLiteral("height")).toInt(1080), 16, 16384);
        s.fps = std::clamp(o.value(QStringLiteral("fps")).toDouble(60), 1.0, 240.0);
        s.monitor = o.value(QStringLiteral("monitor")).toString();
        s.fullscreen = o.value(QStringLiteral("fullscreen")).toBool(false);
        out.push_back(s);
    }
    return out;
}

bool save(const QString& path, const QVector<VirtualScreen>& list, QString* error) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QJsonArray arr;
    for (const VirtualScreen& s : list) {
        QJsonObject o;
        o.insert(QStringLiteral("name"), s.name);
        o.insert(QStringLiteral("width"), s.width);
        o.insert(QStringLiteral("height"), s.height);
        o.insert(QStringLiteral("fps"), s.fps);
        if (!s.monitor.isEmpty()) o.insert(QStringLiteral("monitor"), s.monitor);
        if (s.fullscreen) o.insert(QStringLiteral("fullscreen"), true);
        arr.append(o);
    }
    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("app"), QStringLiteral("Flow Spout Viewer"));
    root.insert(QStringLiteral("screens"), arr);
    // Written whole and then renamed: Flow never reads half a file.
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        if (error) *error = f.errorString();
        return false;
    }
    f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (!f.commit()) {
        if (error) *error = f.errorString();
        return false;
    }
    return true;
}

} // namespace flowspout::screens
