/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

// Flow Spout Viewer.
//
//   flow-spout-viewer [--demo] [--screens FILE] [--select NAME] [--screenshot FILE.png]
//
// --demo: made-up senders instead of Spout (the only choice outside Windows).
// --screens: another virtual screens file (Flow reads the default one).
// --screenshot: takes a picture of the window after two seconds and quits.

#include "main_window.h"
#include "theme.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QTimer>

int main(int argc, char** argv) {
    QApplication::setAttribute(Qt::AA_ShareOpenGLContexts);
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("Flow"));
    QApplication::setApplicationName(QStringLiteral("Flow Spout Viewer"));
    QApplication::setApplicationVersion(QStringLiteral(FSV_VERSION));
    flowspout::app::applyTheme(app);

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption demo(QStringLiteral("demo"), QStringLiteral("Made-up senders instead of Spout."));
    QCommandLineOption screensFile(QStringLiteral("screens"), QStringLiteral("The virtual screens file."), QStringLiteral("file"));
    QCommandLineOption select(QStringLiteral("select"), QStringLiteral("The sender shown first."), QStringLiteral("name"));
    QCommandLineOption shot(QStringLiteral("screenshot"), QStringLiteral("Saves a picture of the window and quits."), QStringLiteral("file"));
    QCommandLineOption grid(QStringLiteral("grid"), QStringLiteral("With --screenshot: the senders as a grid."));
    parser.addOptions({demo, screensFile, select, shot, grid});
    parser.process(app);

    flowspout::app::Options options;
#ifdef _WIN32
    options.demo = parser.isSet(demo);
#else
    options.demo = true; // Spout is Windows only
#endif
    options.screensPath = parser.value(screensFile);
    options.select = parser.value(select);

    flowspout::app::MainWindow window(options);
    window.show();
    if (parser.isSet(shot)) {
        const QString file = parser.value(shot);
        QTimer::singleShot(2000, &window, [&window, file] {
            window.grab().save(file);
            QApplication::quit();
        });
    }
    return app.exec();
}
