/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#include "frame_view.h"
#include "main_window.h"
#include "output_window.h"
#include "theme.h"

#include <QApplication>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace flowspout;
using namespace flowspout::app;

class AppTests : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        QStandardPaths::setTestModeEnabled(true);
        QSettings().clear();
    }

    void placement() {
        // 16:9 in a square: fitted it leaves bands above and below.
        const QRectF fit = FrameView::placement(QSizeF(1920, 1080), QSizeF(960, 960), FrameView::Fit::Fit, 1);
        QCOMPARE(fit, QRectF(0, 210, 960, 540));
        const QRectF fill = FrameView::placement(QSizeF(1920, 1080), QSizeF(960, 960), FrameView::Fit::Fill, 1);
        QCOMPARE(fill.height(), 960.0);
        QVERIFY(fill.width() > 960);
        // 1:1 on a 2x screen: half the size in device independent pixels.
        const QRectF one = FrameView::placement(QSizeF(1920, 1080), QSizeF(960, 960), FrameView::Fit::Actual, 2);
        QCOMPARE(one.size(), QSizeF(960, 540));
    }

    void channels() {
        QImage img(2, 1, QImage::Format_ARGB32);
        img.setPixelColor(0, 0, QColor(200, 100, 50, 0));
        img.setPixelColor(1, 0, QColor(10, 20, 30, 255));
        // Opaque without the checker: alpha 0 still shows its colour.
        const QImage opaque = FrameView::shown(img, FrameView::Channel::Rgb, false);
        QCOMPARE(opaque.pixelColor(0, 0), QColor(200, 100, 50, 255));
        QCOMPARE(FrameView::shown(img, FrameView::Channel::Rgb, true).pixelColor(0, 0).alpha(), 0);
        QCOMPARE(qGray(FrameView::shown(img, FrameView::Channel::Red, false).pixel(0, 0)), 200);
        QCOMPARE(qGray(FrameView::shown(img, FrameView::Channel::Alpha, false).pixel(1, 0)), 255);
    }

    void window() {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("virtual-screens.json"));
        Options o;
        o.demo = true;
        o.screensPath = path;
        MainWindow w(o);
        w.show();
        QVERIFY(w.virtualScreens().isEmpty());
        QVERIFY(w.senderRows() >= 3); // the demo senders
        const QString name = w.addScreen();
        QCOMPARE(name, QStringLiteral("Virtual Screen 1"));
        QCOMPARE(screens::load(path).size(), 1); // Flow sees it at once
        QVERIFY(w.renameScreen(name, QStringLiteral("LED Wall")));
        QVERIFY(!w.renameScreen(QStringLiteral("LED Wall"), QStringLiteral("Resolume Arena"))); // a sender's name
        w.resizeScreen(QStringLiteral("LED Wall"), 3840, 1080);
        const auto saved = screens::load(path);
        QCOMPARE(saved.size(), 1);
        QCOMPARE(saved[0].name, QStringLiteral("LED Wall"));
        QCOMPARE(saved[0].width, 3840);
        QCOMPARE(w.selected(), QStringLiteral("LED Wall"));

        // A demo sender reaches the viewer.
        w.select(QStringLiteral("Flow · Output 1"));
        QTRY_VERIFY_WITH_TIMEOUT(!w.view()->image().isNull(), 5000);
        QCOMPARE(w.view()->image().size(), QSize(1920, 1080));
        w.removeScreen(QStringLiteral("LED Wall"));
        QVERIFY(screens::load(path).isEmpty());
    }

    // Two pictures in windows of their own, one locked at 50 fps.
    void windows() {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("virtual-screens.json"));
        QVERIFY(screens::save(path, {VirtualScreen{QStringLiteral("LED Wall"), 1280, 720}}));
        {
            Options o;
            o.demo = true;
            o.screensPath = path;
            MainWindow w(o);
            w.show();
            const QString name = QStringLiteral("LED Wall"); // the demo sends to the first virtual screen at 60
            w.setScreenFps(name, 50);
            QCOMPARE(screens::load(path)[0].fps, 50.0);
            w.openOutputWindow(name);
            w.openOutputWindow(QStringLiteral("Flow · Output 1"));
            QCOMPARE(w.outputs().size(), 2);
            OutputWindow* locked = w.outputWindow(name);
            QVERIFY(locked && !locked->isFull());
            QVERIFY(!locked->onGpu()); // offscreen: the CPU
            QCOMPARE(locked->rate(), 50.0);
            QCOMPARE(w.outputWindow(QStringLiteral("Flow · Output 1"))->rate(), 0.0); // not a virtual screen: its own timing
            // The demo sends 60 a second; the window shows 50.
            QTest::qWait(2300);
            QVERIFY2(qAbs(locked->shownPerSecond() - 50) <= 2, qPrintable(QString::number(locked->shownPerSecond())));
            QVERIFY(!locked->view()->image().isNull());
            // Auto: Flow's rate (the demo's 60).
            w.setScreenFps(name, 0);
            QCOMPARE(locked->rate(), 60.0);
            locked->move(locked->pos() + QPoint(30, 20));
            QTRY_VERIFY_WITH_TIMEOUT(screens::load(path)[0].windowed, 3000);
            w.close(); // the windows close but are remembered
        }
        const auto saved = screens::load(path);
        QVERIFY(saved[0].windowed);
        QVERIFY(!saved[0].window.isEmpty());
        // Back at the next start.
        Options o;
        o.demo = true;
        o.screensPath = path;
        MainWindow again(o);
        again.show();
        QTRY_COMPARE_WITH_TIMEOUT(again.outputs().size(), 1, 3000);
        again.close();
    }
};

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    applyTheme(app);
    AppTests t;
    return QTest::qExec(&t, argc, argv);
}
#include "app_tests.moc"
