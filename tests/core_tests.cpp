/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#include "frame_stats.h"
#include "sender.h"
#include "virtual_screens.h"

#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>

using namespace flowspout;

class CoreTests : public QObject {
    Q_OBJECT
private slots:
    void formats() {
        QCOMPARE(formatName(dxgi::Bgra8), QStringLiteral("BGRA8"));
        QCOMPARE(formatName(dxgi::Rgba16F), QStringLiteral("RGBA16F"));
        QCOMPARE(imageFormat(dxgi::Bgra8), QImage::Format_ARGB32);
        QCOMPARE(imageFormat(dxgi::Unknown), QImage::Format_ARGB32); // DirectX 9 senders
        QCOMPARE(imageFormat(dxgi::Rgba8), QImage::Format_RGBA8888);
        QCOMPARE(imageFormat(dxgi::Rgb10A2), QImage::Format_A2BGR30_Premultiplied);
        QCOMPARE(imageFormat(dxgi::Rgba16F), QImage::Format_Invalid);
    }

    // The bytes of a BGRA texture read as ARGB32 give the right colours.
    void bgraBytes() {
        const uchar bgra[4] = {10, 20, 30, 255};
        const QImage img(bgra, 1, 1, 4, imageFormat(dxgi::Bgra8));
        QCOMPARE(img.pixelColor(0, 0), QColor(30, 20, 10, 255));
        const uchar rgba[4] = {10, 20, 30, 255};
        const QImage img2(rgba, 1, 1, 4, imageFormat(dxgi::Rgba8));
        QCOMPARE(img2.pixelColor(0, 0), QColor(10, 20, 30, 255));
        // R10G10B10A2: red full, the rest 0, alpha full.
        const quint32 px = 1023u | (3u << 30);
        const QImage img3(reinterpret_cast<const uchar*>(&px), 1, 1, 4, imageFormat(dxgi::Rgb10A2));
        QCOMPARE(img3.pixelColor(0, 0).red(), 255);
        QCOMPARE(img3.pixelColor(0, 0).blue(), 0);
    }

    void screensRoundTrip() {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("sub/virtual-screens.json"));
        QVERIFY(screens::load(path).isEmpty()); // no file yet
        QVector<VirtualScreen> list;
        list.push_back({QStringLiteral("LED Wall"), 3840, 1080, 50, QStringLiteral("\\\\.\\DISPLAY2"), true});
        list.push_back({QStringLiteral("Virtual Screen 1")});
        VirtualScreen win{QStringLiteral("Stage Left"), 1280, 720};
        win.windowed = true;
        win.window = QRect(-1800, 40, 960, 540); // a monitor on the left
        list.push_back(win);
        QVERIFY(screens::save(path, list));
        QCOMPARE(screens::load(path), list);

        // What Flow reads: name, width and height at the top of each screen.
        QFile f(path);
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QJsonObject root = QJsonDocument::fromJson(f.readAll()).object();
        QCOMPARE(root.value("version").toInt(), 1);
        const QJsonObject first = root.value("screens").toArray().at(0).toObject();
        QCOMPARE(first.value("name").toString(), QStringLiteral("LED Wall"));
        QCOMPARE(first.value("width").toInt(), 3840);
        QCOMPARE(first.value("height").toInt(), 1080);
    }

    void screensBadInput() {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("v.json"));
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(R"({"screens":[{"name":"  A  "},{"name":"a"},{"name":""},{"name":"B","width":99999,"height":-4}]})");
        f.close();
        const auto list = screens::load(path);
        QCOMPARE(list.size(), 2); // a doubled name (any case) and an empty one are dropped
        QCOMPARE(list[0].name, QStringLiteral("A"));
        QCOMPARE(list[1].width, 16384);
        QCOMPARE(list[1].height, 16);
        QString error;
        QFile g(dir.filePath(QStringLiteral("broken.json")));
        QVERIFY(g.open(QIODevice::WriteOnly));
        g.write("{nope");
        g.close();
        QVERIFY(screens::load(g.fileName(), &error).isEmpty());
        QVERIFY(!error.isEmpty());
    }

    void rates() {
        // Set by hand: that rate, whatever the sender does.
        QCOMPARE(screens::lockedRate(50, 60), 50.0);
        // Auto: Flow's rate, rounded to the video rate it is.
        QCOMPARE(screens::lockedRate(0, 49.7), 50.0);
        QCOMPARE(screens::lockedRate(0, 59.95), 59.94);
        QCOMPARE(screens::lockedRate(0, 23.98), 23.976);
        QCOMPARE(screens::lockedRate(0, 37), 37.0); // no video rate near it
        QCOMPARE(screens::lockedRate(0, 0), 0.0);   // not known yet: no lock
        // Old files said 60 by default; a missing or 0 fps is auto.
        QTemporaryDir dir;
        QFile f(dir.filePath(QStringLiteral("v.json")));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(R"({"screens":[{"name":"A"},{"name":"B","fps":0},{"name":"C","fps":500},{"name":"D","window":[0,0,10,10]}]})");
        f.close();
        const auto list = screens::load(f.fileName());
        QCOMPARE(list[0].fps, 0.0);
        QCOMPARE(list[1].fps, 0.0);
        QCOMPARE(list[2].fps, 240.0);
        QVERIFY(list[3].window.isEmpty()); // too small to be a window
    }

    void names() {
        QVector<VirtualScreen> list;
        QCOMPARE(screens::freeName(list), QStringLiteral("Virtual Screen 1"));
        list.push_back({QStringLiteral("virtual screen 1")});
        list.push_back({QStringLiteral("Virtual Screen 3")});
        QCOMPARE(screens::freeName(list), QStringLiteral("Virtual Screen 2"));
        QCOMPARE(screens::cleanName(QStringLiteral("  Stage:  Left/Right*  ")), QStringLiteral("Stage LeftRight"));
        QCOMPARE(screens::cleanName(QString(300, QLatin1Char('x'))).size(), 255);
    }

    void stats() {
        FrameStats s;
        for (int i = 0; i <= 60; ++i) s.add(i * 1000.0 / 60.0, i);
        QVERIFY(qAbs(s.fps() - 60.0) < 0.01);
        QVERIFY(s.jitterMs() < 0.01);
        QCOMPARE(s.dropped(), 0);
        s.add(61 * 1000.0 / 60.0, 64); // 61, 62, 63 never came
        QCOMPARE(s.dropped(), 3);
        s.add(62 * 1000.0 / 60.0, 0); // the sender started again: not a loss
        QCOMPARE(s.dropped(), 3);
        s.add(5000, -1); // a sender that does not count
        QCOMPARE(s.dropped(), 3);
        QCOMPARE(s.fps(), 0.0); // one frame in the last second
        s.reset();
        QCOMPARE(s.received(), 0);
    }

    void histogramCounts() {
        QImage img(8, 8, QImage::Format_ARGB32);
        img.fill(QColor(255, 0, 128));
        const Histogram h = histogram(img, 1);
        QCOMPARE(h.r[255], 64u);
        QCOMPARE(h.g[0], 64u);
        QCOMPARE(h.b[128], 64u);
        QCOMPARE(h.peak, 64u);
        QCOMPARE(histogram(img, 2).r[255], 16u);
        QCOMPARE(histogram(QImage()).peak, 0u);
    }

    void demoBackend() {
        auto b = Backend::createDemo({{QStringLiteral("LED Wall"), 1920, 1080, dxgi::Rgba8}});
        const auto list = b->senders();
        QVERIFY(list.size() >= 2);
        QCOMPARE(list.front().name, QStringLiteral("LED Wall"));
        QVERIFY(!b->open(QStringLiteral("not there")));
        auto rx = b->open(QStringLiteral("LED Wall"));
        QVERIFY(rx);
        Frame f;
        Receiver::Result r = Receiver::Result::NoNewFrame;
        for (int i = 0; i < 100 && r != Receiver::Result::NewFrame; ++i) {
            r = rx->receive(f);
            if (r != Receiver::Result::NewFrame) QThread::msleep(5);
        }
        QCOMPARE(int(r), int(Receiver::Result::NewFrame));
        QCOMPARE(f.image.size(), QSize(1920, 1080));
        QVERIFY(f.senderFrame >= 0);
        QCOMPARE(f.senderFps, 60.0);
    }
};

int main(int argc, char** argv) {
    QGuiApplication app(argc, argv); // the demo draws text
    CoreTests t;
    return QTest::qExec(&t, argc, argv);
}
#include "core_tests.moc"
