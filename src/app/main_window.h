/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#pragma once

// The window: the senders on the left (the virtual screens first), the
// picture in the middle with its numbers, and on the right the virtual
// screens, the full screen output and the analysis.

#include "frame_stats.h"
#include "sender.h"
#include "virtual_screens.h"

#include <QElapsedTimer>
#include <QHash>
#include <QMainWindow>
#include <QPointer>
#include <QThread>

#include <memory>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QSpinBox;
class QToolButton;

namespace flowspout::app {

class FrameView;
class HistogramView;
class OutputWindow;
class ReceiverHub;
class Segmented;
class StatCard;

struct Options {
    bool demo = false;
    QString screensPath; // "" : screens::defaultPath()
    QString select;      // the sender to show first
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(const Options& options, QWidget* parent = nullptr);
    ~MainWindow() override;

    QString selected() const { return m_selected; }
    void select(const QString& sender);
    const QVector<VirtualScreen>& virtualScreens() const { return m_screens; }
    int senderRows() const;
    // Adds a virtual screen with the first free name; returns its name.
    QString addScreen();
    void removeScreen(const QString& name);
    bool renameScreen(const QString& from, const QString& to);
    void resizeScreen(const QString& name, int width, int height);
    QString snapshot(); // the file written, or "" when there was nothing to save
    void setScreenFps(const QString& name, double fps);
    // The open outputs (windows and full screens).
    QStringList outputs() const;
    OutputWindow* outputWindow(const QString& sender) const;
    void openOutputWindow(const QString& sender) { openWindow(sender); }
    FrameView* view() const { return m_view; }

protected:
    void closeEvent(QCloseEvent* e) override;

private:
    void buildUi();
    QWidget* buildSenders();
    QWidget* buildCenter();
    QWidget* buildRight();
    void buildMenus();

    void refreshSenders();
    void rebuildList();
    void updateItem(QListWidgetItem* item);
    void updateWanted();
    void updateCards();
    void updateScreenEditor();
    void updateFullscreenControls();
    void updateStatus();
    void saveScreens();
    // Full screen on the monitor chosen (on), or closes the output (off).
    void showOutput(const QString& sender, bool on);
    // In a window of its own, where it was last.
    void openWindow(const QString& sender);
    OutputWindow* output(const QString& sender);
    OutputWindow* makeOutput(const QString& sender);
    void updateRates();
    void outputPlaced(const QString& sender);
    void onFrame(const QString& sender, const Frame& frame);
    void onThumbnail(const QString& sender, const QImage& image, double senderFps);
    void onState(const QString& sender, int state);

    bool isVirtual(const QString& name) const;
    VirtualScreen* screen(const QString& name);
    SenderInfo info(const QString& name) const;
    bool active(const QString& name) const;

    Options m_options;
    std::unique_ptr<Backend> m_backend;
    QThread m_thread;
    ReceiverHub* m_hub = nullptr;
    QElapsedTimer m_clock;

    QVector<VirtualScreen> m_screens;
    QVector<SenderInfo> m_senders;
    QHash<QString, QImage> m_thumbs;
    QHash<QString, int> m_states;
    QHash<QString, qint64> m_lastFrameMs; // the last thumbnail or frame of each sender
    QHash<QString, FrameStats> m_stats;
    QHash<QString, double> m_senderFps;
    QHash<QString, QPointer<OutputWindow>> m_outputs;
    QString m_selected;
    bool m_frozen = false;
    qint64 m_lastHistogram = 0;

    // Senders.
    QListWidget* m_list = nullptr;
    Segmented* m_listMode = nullptr;
    QLabel* m_countLabel = nullptr;
    QCheckBox* m_showIdle = nullptr;
    // Center.
    StatCard* m_cardSize = nullptr;
    StatCard* m_cardFps = nullptr;
    StatCard* m_cardDropped = nullptr;
    StatCard* m_cardFrame = nullptr;
    StatCard* m_cardSource = nullptr;
    QLabel* m_viewTitle = nullptr;
    Segmented* m_fit = nullptr;
    Segmented* m_channel = nullptr;
    QToolButton* m_safe = nullptr;
    QToolButton* m_checker = nullptr;
    QToolButton* m_freeze = nullptr;
    FrameView* m_view = nullptr;
    // Right.
    QListWidget* m_screenList = nullptr;
    QLineEdit* m_screenName = nullptr;
    QComboBox* m_screenPreset = nullptr;
    QSpinBox* m_screenWidth = nullptr;
    QSpinBox* m_screenHeight = nullptr;
    QComboBox* m_screenFps = nullptr;
    QPushButton* m_windowButton = nullptr;
    QCheckBox* m_gpu = nullptr;
    QTimer* m_saveTimer = nullptr;
    QPushButton* m_removeScreen = nullptr;
    QLabel* m_flowHint = nullptr;
    QWidget* m_screenEditor = nullptr;
    QLabel* m_fullTarget = nullptr;
    QComboBox* m_monitor = nullptr;
    QPushButton* m_fullButton = nullptr;
    QCheckBox* m_overlay = nullptr;
    QCheckBox* m_picker = nullptr;
    HistogramView* m_histogram = nullptr;
    // Status bar.
    QLabel* m_statusBackend = nullptr;
    QLabel* m_statusReceiving = nullptr;
    QLabel* m_statusCount = nullptr;
    QLabel* m_statusAdapter = nullptr;
    QLabel* m_statusUptime = nullptr;
};

} // namespace flowspout::app
