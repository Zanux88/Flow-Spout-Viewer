/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#include "main_window.h"

#include "frame_view.h"
#include "gpu_view.h"
#include "output_window.h"
#include "receiver_hub.h"
#include "theme.h"
#include "widgets.h"

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QRegularExpression>
#include <QStyle>
#include <QLocale>
#include <QMenu>
#include <QScreen>
#include <QSettings>
#include <QSpinBox>
#include <QSplitter>
#include <QStandardPaths>
#include <QStatusBar>
#include <QStyledItemDelegate>
#include <QTimer>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <numeric>

namespace flowspout::app {

namespace {

enum Role {
    NameRole = Qt::UserRole,
    DetailRole,
    RateRole,
    VirtualRole,
    StateRole, // 0 receiving, 1 waiting / idle, 2 not readable
};

constexpr int kIdleMs = 2000; // a sender without frames for this long is idle

struct Preset {
    const char* label;
    int w, h;
};
constexpr Preset kPresets[] = {
    {"1920 × 1080 (Full HD)", 1920, 1080}, {"3840 × 2160 (4K UHD)", 3840, 2160}, {"2560 × 1440", 2560, 1440},
    {"1280 × 720 (HD)", 1280, 720},        {"1080 × 1920 (vertical)", 1080, 1920}, {"4096 × 2160 (DCI 4K)", 4096, 2160},
};

// A sender of the list: its thumbnail, name, size and state. As a row in the
// list, as a tile in the grid.
class SenderDelegate : public QStyledItemDelegate {
public:
    explicit SenderDelegate(QListWidget* list) : QStyledItemDelegate(list), m_list(list) {}

    bool grid() const { return m_list->viewMode() == QListView::IconMode; }

    QSize sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const override {
        // A row is as wide as the list: no sideways scrolling.
        return grid() ? QSize(150, 128) : QSize(std::max(200, m_list->viewport()->width()), 82);
    }

    void paint(QPainter* p, const QStyleOptionViewItem& opt, const QModelIndex& index) const override {
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        const QRect r = opt.rect;
        const bool sel = opt.state & QStyle::State_Selected;
        const bool hover = opt.state & QStyle::State_MouseOver;
        p->fillRect(r, sel ? QColor(29, 44, 71) : hover ? QColor(28, 33, 41) : QColor(23, 26, 32));
        if (!grid()) {
            p->setPen(QColor(31, 35, 43));
            p->drawLine(r.bottomLeft(), r.bottomRight());
        }
        const QString name = index.data(NameRole).toString();
        const QString detail = index.data(DetailRole).toString();
        const QString rate = index.data(RateRole).toString();
        const bool virt = index.data(VirtualRole).toBool();
        const int state = index.data(StateRole).toInt();
        const QPixmap thumb = index.data(Qt::DecorationRole).value<QPixmap>();

        const QRect tr = grid() ? QRect(r.left() + 8, r.top() + 8, r.width() - 16, (r.width() - 16) * 9 / 16)
                                : QRect(r.left() + 12, r.top() + 9, 112, 63);
        QPainterPath clip;
        clip.addRoundedRect(QRectF(tr), 6, 6);
        p->setClipPath(clip);
        p->fillRect(tr, QColor(15, 17, 21));
        if (!thumb.isNull() && state == 0) {
            const QSize s = thumb.size().scaled(tr.size(), Qt::KeepAspectRatio);
            p->drawPixmap(QRect(tr.center() - QPoint(s.width() / 2, s.height() / 2), s), thumb);
        } else {
            QFont f = opt.font;
            f.setPointSizeF(f.pointSizeF() * 0.82);
            p->setFont(f);
            p->setPen(QColor(92, 99, 112));
            p->drawText(tr, Qt::AlignCenter, state == 2 ? QObject::tr("format not readable")
                                             : virt     ? QObject::tr("waiting for Flow")
                                                        : QObject::tr("no frames"));
        }
        p->setClipping(false);
        p->setBrush(Qt::NoBrush);
        p->setPen(QPen(virt ? QColor(109, 79, 208) : QColor(44, 49, 59), 1, virt && state != 0 ? Qt::DashLine : Qt::SolidLine));
        p->drawRoundedRect(QRectF(tr).adjusted(0.5, 0.5, -0.5, -0.5), 6, 6);

        // The light: green when frames arrive.
        const QColor led = state == 0 ? QColor(34, 197, 94) : state == 2 ? QColor(245, 165, 36) : QColor(92, 99, 112);
        const QFontMetrics fm(opt.font);
        if (grid()) {
            QFont f = opt.font;
            f.setBold(true);
            p->setFont(f);
            p->setPen(QColor(231, 234, 240));
            const QRect nr(r.left() + 22, tr.bottom() + 6, r.width() - 30, fm.height());
            p->drawText(nr, Qt::AlignLeft | Qt::AlignVCenter, QFontMetrics(f).elidedText(name, Qt::ElideRight, nr.width()));
            p->setPen(Qt::NoPen);
            p->setBrush(led);
            p->drawEllipse(QPointF(r.left() + 13, nr.center().y() + 1), 4, 4);
            f.setBold(false);
            f.setPointSizeF(f.pointSizeF() * 0.88);
            p->setFont(f);
            p->setPen(QColor(139, 147, 161));
            p->drawText(QRect(r.left() + 8, nr.bottom() + 1, r.width() - 16, fm.height()), Qt::AlignLeft | Qt::AlignVCenter,
                        QFontMetrics(f).elidedText(detail, Qt::ElideRight, r.width() - 16));
        } else {
            const int x = tr.right() + 12;
            const int w = r.right() - x - 26;
            QFont f = opt.font;
            f.setBold(true);
            p->setFont(f);
            p->setPen(QColor(231, 234, 240));
            int y = r.top() + 11;
            p->drawText(QRect(x, y, w, fm.height()), Qt::AlignLeft | Qt::AlignVCenter,
                        QFontMetrics(f).elidedText(name, Qt::ElideRight, w));
            y += fm.height() + 3;
            f.setBold(false);
            f.setPointSizeF(f.pointSizeF() * 0.92);
            p->setFont(f);
            int tx = x;
            if (virt) {
                QFont tf = f;
                tf.setBold(true);
                tf.setPointSizeF(f.pointSizeF() * 0.82);
                const QString tag = QObject::tr("VIRTUAL");
                const QRect tagRect(tx, y + 1, QFontMetrics(tf).horizontalAdvance(tag) + 10, fm.height() - 2);
                p->setPen(QColor(109, 79, 208));
                p->setBrush(QColor(42, 29, 74));
                p->drawRoundedRect(QRectF(tagRect).adjusted(0.5, 0.5, -0.5, -0.5), 4, 4);
                p->setFont(tf);
                p->setPen(QColor(199, 179, 255));
                p->drawText(tagRect, Qt::AlignCenter, tag);
                p->setFont(f);
                tx = tagRect.right() + 6;
            }
            p->setPen(QColor(139, 147, 161));
            p->drawText(QRect(tx, y, x + w - tx, fm.height()), Qt::AlignLeft | Qt::AlignVCenter,
                        QFontMetrics(f).elidedText(detail, Qt::ElideRight, x + w - tx));
            y += fm.height() + 2;
            p->drawText(QRect(x, y, w, fm.height()), Qt::AlignLeft | Qt::AlignVCenter, QFontMetrics(f).elidedText(rate, Qt::ElideRight, w));
            p->setPen(Qt::NoPen);
            if (state == 0) {
                QColor glow = led;
                glow.setAlpha(80);
                p->setBrush(glow);
                p->drawEllipse(QPointF(r.right() - 14, r.center().y()), 7, 7);
            }
            p->setBrush(led);
            p->drawEllipse(QPointF(r.right() - 14, r.center().y()), 4.5, 4.5);
        }
        p->restore();
    }

private:
    QListWidget* m_list;
};

QString sizeText(int w, int h) { return QStringLiteral("%1 × %2").arg(w).arg(h); }

QString fpsText(double fps) { return fps > 0 ? QStringLiteral("%1 fps").arg(fps, 0, 'f', fps < 100 ? 2 : 1) : QStringLiteral("–"); }

QString snapshotFolder() {
    return QStandardPaths::writableLocation(QStandardPaths::PicturesLocation) + QStringLiteral("/Flow Spout Viewer");
}

} // namespace

MainWindow::MainWindow(const Options& options, QWidget* parent) : QMainWindow(parent), m_options(options) {
    m_clock.start();
    if (m_options.screensPath.isEmpty()) m_options.screensPath = screens::defaultPath();
    m_screens = screens::load(m_options.screensPath);
    if (m_options.demo) {
        // The demo pretends Flow sends to the first virtual screen.
        QVector<SenderInfo> extra;
        if (!m_screens.isEmpty()) extra.push_back({m_screens.front().name, m_screens.front().width, m_screens.front().height, dxgi::Rgba8});
        m_backend = Backend::createDemo(extra);
    } else {
        m_backend = Backend::create(false);
    }

    setWindowTitle(QStringLiteral("Flow Spout Viewer"));
    setWindowIcon(QIcon(QStringLiteral(":/fsv/flow-spout-viewer-icona-256.png")));
    buildUi();
    buildMenus();

    // The receivers, on a thread of their own.
    m_hub = new ReceiverHub(m_backend.get());
    m_hub->moveToThread(&m_thread);
    connect(&m_thread, &QThread::started, m_hub, &ReceiverHub::start);
    connect(&m_thread, &QThread::finished, m_hub, &QObject::deleteLater);
    connect(m_hub, &ReceiverHub::frame, this, &MainWindow::onFrame);
    connect(m_hub, &ReceiverHub::thumbnail, this, &MainWindow::onThumbnail);
    connect(m_hub, &ReceiverHub::state, this, &MainWindow::onState);
    m_thread.start();

    QSettings settings;
    restoreGeometry(settings.value(QStringLiteral("window/geometry")).toByteArray());
    m_fit->setCurrent(settings.value(QStringLiteral("view/fit"), 0).toInt());
    m_view->setFit(FrameView::Fit(m_fit->current()));
    m_safe->setChecked(settings.value(QStringLiteral("view/safe"), false).toBool());
    m_view->setSafeAreas(m_safe->isChecked());
    m_overlay->setChecked(settings.value(QStringLiteral("view/overlay"), true).toBool());
    m_view->setOverlayVisible(m_overlay->isChecked());
    m_listMode->setCurrent(settings.value(QStringLiteral("view/grid"), false).toBool() ? 1 : 0);
    m_gpu->setChecked(settings.value(QStringLiteral("output/gpu"), true).toBool());
    m_list->setViewMode(m_listMode->current() == 1 ? QListView::IconMode : QListView::ListMode);

    refreshSenders();
    QString first = m_options.select;
    if (first.isEmpty()) first = settings.value(QStringLiteral("view/selected")).toString();
    if (first.isEmpty() && !m_screens.isEmpty()) first = m_screens.front().name;
    if (first.isEmpty() && !m_senders.isEmpty()) first = m_senders.front().name;
    select(first);

    // The virtual screens that were full screen come back on their monitor,
    // those in a window in their window.
    for (const auto& s : m_screens) {
        if (s.fullscreen) QTimer::singleShot(300, this, [this, n = s.name] { showOutput(n, true); });
        else if (s.windowed) QTimer::singleShot(300, this, [this, n = s.name] { openWindow(n); });
    }

    auto* senders = new QTimer(this);
    connect(senders, &QTimer::timeout, this, &MainWindow::refreshSenders);
    senders->start(1000);
    auto* cards = new QTimer(this);
    connect(cards, &QTimer::timeout, this, [this] {
        updateCards();
        updateStatus();
    });
    cards->start(250);
    auto* rates = new QTimer(this);
    connect(rates, &QTimer::timeout, this, &MainWindow::updateRates);
    rates->start(500);
    connect(qApp, &QGuiApplication::screenAdded, this, &MainWindow::updateFullscreenControls);
    connect(qApp, &QGuiApplication::screenRemoved, this, &MainWindow::updateFullscreenControls);
}

MainWindow::~MainWindow() {
    for (auto& w : m_outputs) {
        if (w) {
            w->disconnect(this);
            w->close();
        }
    }
    QMetaObject::invokeMethod(m_hub, &ReceiverHub::stop, Qt::BlockingQueuedConnection);
    m_thread.quit();
    m_thread.wait();
}

void MainWindow::closeEvent(QCloseEvent* e) {
    QSettings settings;
    settings.setValue(QStringLiteral("window/geometry"), saveGeometry());
    settings.setValue(QStringLiteral("view/fit"), m_fit->current());
    settings.setValue(QStringLiteral("view/safe"), m_safe->isChecked());
    settings.setValue(QStringLiteral("view/overlay"), m_overlay->isChecked());
    settings.setValue(QStringLiteral("view/grid"), m_listMode->current() == 1);
    settings.setValue(QStringLiteral("view/selected"), m_selected);
    settings.setValue(QStringLiteral("output/gpu"), m_gpu->isChecked());
    if (m_saveTimer && m_saveTimer->isActive()) {
        m_saveTimer->stop();
        saveScreens();
    }
    // The outputs stay what they were for the next start: closing the window
    // closes them without forgetting them.
    for (auto& w : m_outputs) {
        if (w) {
            w->disconnect(this);
            w->close();
        }
    }
    m_outputs.clear();
    QMainWindow::closeEvent(e);
}

// --- building ---------------------------------------------------------------------

void MainWindow::buildUi() {
    auto* central = new QWidget;
    auto* row = new QHBoxLayout(central);
    row->setContentsMargins(6, 6, 6, 6);
    row->setSpacing(6);
    auto* split = new QSplitter(Qt::Horizontal);
    split->setChildrenCollapsible(false);
    split->addWidget(buildSenders());
    split->addWidget(buildCenter());
    split->addWidget(buildRight());
    split->setStretchFactor(0, 0);
    split->setStretchFactor(1, 1);
    split->setStretchFactor(2, 0);
    split->setSizes({340, 900, 330});
    row->addWidget(split);
    setCentralWidget(central);
    resize(1536, 900);

    m_statusBackend = new QLabel(m_backend->name());
    m_statusReceiving = new QLabel;
    m_statusCount = new QLabel;
    m_statusAdapter = new QLabel;
    m_statusUptime = new QLabel;
    statusBar()->addWidget(m_statusBackend);
    statusBar()->addWidget(m_statusReceiving);
    statusBar()->addWidget(m_statusCount);
    statusBar()->addPermanentWidget(m_statusAdapter);
    statusBar()->addPermanentWidget(m_statusUptime);
    const QString adapter = m_backend->adapter();
    m_statusAdapter->setText(adapter.isEmpty() ? QString() : tr("GPU %1").arg(adapter));
}

QWidget* MainWindow::buildSenders() {
    auto* pane = new Pane(tr("Spout senders"));
    pane->setMinimumWidth(280);
    m_listMode = new Segmented({tr("List"), tr("Grid")});
    pane->headButtons()->addWidget(m_listMode);
    m_list = new QListWidget;
    m_list->setObjectName("senderList");
    m_list->setItemDelegate(new SenderDelegate(m_list));
    m_list->setMouseTracking(true);
    m_list->setResizeMode(QListView::Adjust);
    m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    pane->body()->addWidget(m_list);
    m_countLabel = new QLabel;
    m_countLabel->setObjectName("muted");
    m_showIdle = new QCheckBox(tr("Show idle"));
    m_showIdle->setChecked(true);
    pane->foot()->addWidget(m_countLabel);
    pane->foot()->addStretch();
    pane->foot()->addWidget(m_showIdle);

    connect(m_listMode, &Segmented::changed, this, [this](int i) {
        m_list->setViewMode(i == 1 ? QListView::IconMode : QListView::ListMode);
        m_list->setSpacing(i == 1 ? 4 : 0);
        m_list->setMovement(QListView::Static);
        rebuildList();
    });
    connect(m_list, &QListWidget::currentItemChanged, this, [this](QListWidgetItem* item) {
        if (item) select(item->data(NameRole).toString());
    });
    connect(m_showIdle, &QCheckBox::toggled, this, &MainWindow::rebuildList);
    m_list->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_list, &QWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
        QListWidgetItem* item = m_list->itemAt(pos);
        if (!item) return;
        const QString name = item->data(NameRole).toString();
        QMenu menu(this);
        menu.addAction(tr("Open in a window"), this, [this, name] { openWindow(name); });
        QMenu* full = menu.addMenu(tr("Full screen on"));
        const auto list = QGuiApplication::screens();
        for (int i = 0; i < list.size(); ++i) {
            QScreen* sc = list[i];
            const QSize px = sc->size() * sc->devicePixelRatio();
            full->addAction(tr("Monitor %1 · %2").arg(i + 1).arg(sizeText(px.width(), px.height())), this, [this, name, sc] {
                makeOutput(name)->showOn(sc);
                outputPlaced(name);
            });
        }
        if (m_outputs.value(name)) menu.addAction(tr("Close its output"), this, [this, name] { showOutput(name, false); });
        menu.exec(m_list->viewport()->mapToGlobal(pos));
    });
    return pane;
}

QWidget* MainWindow::buildCenter() {
    auto* box = new QWidget;
    auto* col = new QVBoxLayout(box);
    col->setContentsMargins(0, 0, 0, 0);
    col->setSpacing(6);
    auto* cards = new QHBoxLayout;
    cards->setSpacing(6);
    m_cardSize = new StatCard(tr("Resolution"));
    m_cardFps = new StatCard(tr("Frame rate"));
    m_cardDropped = new StatCard(tr("Dropped"));
    m_cardFrame = new StatCard(tr("Frame"));
    m_cardSource = new StatCard(tr("Source"));
    for (auto* c : {m_cardSize, m_cardFps, m_cardDropped, m_cardFrame, m_cardSource}) cards->addWidget(c);
    col->addLayout(cards);

    auto* pane = new Pane(QString());
    m_viewTitle = new QLabel;
    m_viewTitle->setObjectName("paneTitle");
    auto* head = pane->headButtons();
    m_fit = new Segmented({tr("Fit"), tr("Fill"), tr("1:1")});
    m_fit->setToolTip(tr("Fit: all the picture. Fill: the window full. 1:1: one pixel of the picture on one pixel of the screen"));
    m_channel = new Segmented({tr("RGB"), tr("R"), tr("G"), tr("B"), tr("Alpha")});
    m_channel->setToolTip(tr("One channel at a time, in grey"));
    m_safe = toggleButton(tr("Safe areas"), tr("Action safe (93 %) and title safe (90 %)"));
    m_checker = toggleButton(tr("Checker"), tr("The transparency of the picture over a checkerboard. Off: the picture is "
                                               "shown opaque, as many senders leave their alpha at 0"));
    m_freeze = toggleButton(tr("Freeze"), tr("Holds the picture (the full screen outputs keep going)"));
    auto* snap = new QToolButton;
    snap->setObjectName("toggleButton");
    snap->setText(tr("Snapshot"));
    snap->setToolTip(tr("Saves the picture as PNG in Pictures\\Flow Spout Viewer (Ctrl+S)"));
    head->insertWidget(0, m_viewTitle, 1);
    for (QWidget* w : std::initializer_list<QWidget*>{m_fit, m_channel, m_safe, m_checker, m_freeze, snap}) head->addWidget(w);

    m_view = new FrameView(false);
    auto* frameBox = new QWidget;
    auto* fl = new QVBoxLayout(frameBox);
    fl->setContentsMargins(10, 10, 10, 10);
    fl->addWidget(m_view);
    pane->body()->addWidget(frameBox, 1);
    pane->footWidget()->hide();
    col->addWidget(pane, 1);

    connect(m_fit, &Segmented::changed, this, [this](int i) { m_view->setFit(FrameView::Fit(i)); });
    connect(m_channel, &Segmented::changed, this, [this](int i) { m_view->setChannel(FrameView::Channel(i)); });
    connect(m_safe, &QToolButton::toggled, m_view, &FrameView::setSafeAreas);
    connect(m_checker, &QToolButton::toggled, m_view, &FrameView::setChecker);
    connect(m_freeze, &QToolButton::toggled, this, [this](bool on) { m_frozen = on; });
    connect(snap, &QToolButton::clicked, this, [this] {
        const QString file = snapshot();
        if (!file.isEmpty()) statusBar()->showMessage(tr("Saved %1").arg(QDir::toNativeSeparators(file)), 5000);
    });
    return box;
}

QWidget* MainWindow::buildRight() {
    auto* pane = new Pane(tr("Output"));
    pane->setMinimumWidth(300);
    pane->setMaximumWidth(420);
    auto* body = new QWidget;
    auto* col = new QVBoxLayout(body);
    col->setContentsMargins(10, 8, 10, 10);
    col->setSpacing(6);

    // Virtual screens.
    col->addWidget(sectionLabel(tr("Virtual screens")));
    m_screenList = new QListWidget;
    m_screenList->setObjectName("screenList");
    m_screenList->setMaximumHeight(112);
    col->addWidget(m_screenList);
    auto* buttons = new QHBoxLayout;
    auto* add = new QPushButton(tr("New virtual screen"));
    add->setObjectName("primary");
    m_removeScreen = new QPushButton(tr("Remove"));
    m_removeScreen->setObjectName("danger");
    buttons->addWidget(add, 1);
    buttons->addWidget(m_removeScreen);
    col->addLayout(buttons);

    m_screenEditor = new QWidget;
    auto* form = new QFormLayout(m_screenEditor);
    form->setContentsMargins(0, 4, 0, 0);
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(10);
    m_screenName = new QLineEdit;
    m_screenName->setToolTip(tr("Also the name of the Spout sender Flow makes for this screen"));
    m_screenPreset = new QComboBox;
    for (const Preset& pr : kPresets) m_screenPreset->addItem(QString::fromUtf8(pr.label), QSize(pr.w, pr.h));
    m_screenPreset->addItem(tr("Custom"), QSize());
    m_screenWidth = new QSpinBox;
    m_screenHeight = new QSpinBox;
    for (QSpinBox* s : {m_screenWidth, m_screenHeight}) {
        s->setRange(16, 16384);
        s->setButtonSymbols(QAbstractSpinBox::NoButtons);
        s->setKeyboardTracking(false);
    }
    auto* sizeRow = new QHBoxLayout;
    sizeRow->addWidget(m_screenWidth);
    sizeRow->addWidget(new QLabel(QStringLiteral("×")));
    sizeRow->addWidget(m_screenHeight);
    form->addRow(tr("Name"), m_screenName);
    form->addRow(tr("Size"), m_screenPreset);
    form->addRow(QString(), sizeRow);
    m_screenFps = new QComboBox;
    m_screenFps->addItem(tr("Auto · as Flow sends"), 0.0);
    for (double r : screens::standardRates()) m_screenFps->addItem(tr("Locked %1 fps").arg(QLocale::c().toString(r, 'g', 6)), r);
    m_screenFps->setToolTip(tr("The rate the screen shows its picture at, in its window and full screen. "
                               "Auto: the rate Flow sends (a project at 50 fps: 50). "
                               "Locked: exactly that rate, whatever the sender's timing"));
    form->addRow(tr("Frame rate"), m_screenFps);
    col->addWidget(m_screenEditor);
    m_flowHint = new QLabel;
    m_flowHint->setObjectName("flowHint");
    m_flowHint->setWordWrap(true);
    m_flowHint->setTextFormat(Qt::RichText);
    col->addWidget(m_flowHint);

    // Full screen.
    col->addSpacing(4);
    col->addWidget(sectionLabel(tr("Outputs")));
    auto* fform = new QFormLayout;
    fform->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    fform->setHorizontalSpacing(10);
    m_fullTarget = new QLabel;
    m_fullTarget->setWordWrap(true);
    m_monitor = new QComboBox;
    m_fullButton = new QPushButton;
    m_fullButton->setCheckable(true);
    m_fullButton->setShortcut(QKeySequence(Qt::Key_F11));
    fform->addRow(tr("Picture"), m_fullTarget);
    fform->addRow(tr("Monitor"), m_monitor);
    fform->addRow(QString(), m_fullButton);
    m_windowButton = new QPushButton;
    m_windowButton->setToolTip(tr("The picture in a window of its own: open as many as you like, move them anywhere"));
    fform->addRow(QString(), m_windowButton);
    m_gpu = new QCheckBox(tr("Draw the outputs on the graphics card"));
    m_gpu->setToolTip(tr("DirectX 11: the picture goes from the sender to the screen without passing through the CPU. "
                         "Applies to the outputs opened from now on"));
    fform->addRow(QString(), m_gpu);
    col->addLayout(fform);

    // Analysis.
    col->addSpacing(4);
    col->addWidget(sectionLabel(tr("Analysis")));
    m_overlay = new QCheckBox(tr("Name and frame rate over the picture"));
    m_picker = new QCheckBox(tr("Pixel picker (point at the picture)"));
    col->addWidget(m_overlay);
    col->addWidget(m_picker);
    auto* hl = new QLabel(tr("Histogram"));
    hl->setObjectName("muted");
    col->addWidget(hl);
    m_histogram = new HistogramView;
    col->addWidget(m_histogram);
    col->addStretch();
    pane->body()->addWidget(body, 1);
    auto* folder = new QLabel(tr("Snapshots → Pictures\\Flow Spout Viewer"));
    folder->setObjectName("muted");
    pane->foot()->addWidget(folder);

    connect(add, &QPushButton::clicked, this, [this] {
        const QString name = addScreen();
        select(name);
        m_screenName->setFocus();
        m_screenName->selectAll();
    });
    connect(m_removeScreen, &QPushButton::clicked, this, [this] {
        auto* item = m_screenList->currentItem();
        if (!item) return;
        const QString name = item->text();
        if (QMessageBox::question(this, tr("Remove virtual screen"),
                                  tr("Remove '%1'? Flow will no longer list it among its outputs.").arg(name)) != QMessageBox::Yes)
            return;
        removeScreen(name);
    });
    connect(m_screenList, &QListWidget::currentItemChanged, this, [this](QListWidgetItem* item) {
        if (item) select(item->text());
    });
    connect(m_screenName, &QLineEdit::editingFinished, this, [this] {
        auto* item = m_screenList->currentItem();
        if (!item) return;
        const QString from = item->text(), to = screens::cleanName(m_screenName->text());
        if (to == from) return;
        if (!renameScreen(from, to)) {
            m_screenName->setText(from);
            statusBar()->showMessage(tr("There is already a sender or a virtual screen called '%1'").arg(to), 5000);
        }
    });
    connect(m_screenPreset, &QComboBox::activated, this, [this](int i) {
        const QSize s = m_screenPreset->itemData(i).toSize();
        auto* item = m_screenList->currentItem();
        if (!item || s.isEmpty()) return;
        resizeScreen(item->text(), s.width(), s.height());
    });
    auto sizeEdited = [this] {
        auto* item = m_screenList->currentItem();
        if (item) resizeScreen(item->text(), m_screenWidth->value(), m_screenHeight->value());
    };
    connect(m_screenWidth, &QSpinBox::editingFinished, this, sizeEdited);
    connect(m_screenFps, &QComboBox::activated, this, [this](int i) {
        if (auto* item = m_screenList->currentItem()) setScreenFps(item->text(), m_screenFps->itemData(i).toDouble());
    });
    connect(m_screenHeight, &QSpinBox::editingFinished, this, sizeEdited);

    connect(m_fullButton, &QPushButton::clicked, this, [this](bool on) {
        if (!m_selected.isEmpty()) showOutput(m_selected, on);
    });
    connect(m_windowButton, &QPushButton::clicked, this, [this] {
        if (m_selected.isEmpty()) return;
        OutputWindow* w = m_outputs.value(m_selected);
        if (w && !w->isFull()) showOutput(m_selected, false);
        else openWindow(m_selected);
    });
    connect(m_monitor, &QComboBox::activated, this, [this] {
        const QString monitor = m_monitor->currentData().toString();
        if (VirtualScreen* s = screen(m_selected)) {
            s->monitor = monitor;
            saveScreens();
        }
        if (auto w = m_outputs.value(m_selected); w && w->isFull()) {
            for (QScreen* sc : QGuiApplication::screens()) {
                if (sc->name() == monitor) w->showOn(sc);
            }
        }
    });
    connect(m_overlay, &QCheckBox::toggled, m_view, &FrameView::setOverlayVisible);
    connect(m_picker, &QCheckBox::toggled, m_view, &FrameView::setPicker);
    return pane;
}

void MainWindow::buildMenus() {
    QMenu* file = menuBar()->addMenu(tr("&File"));
    QAction* snap = file->addAction(tr("Snapshot"), this, [this] {
        const QString f = snapshot();
        if (!f.isEmpty()) statusBar()->showMessage(tr("Saved %1").arg(QDir::toNativeSeparators(f)), 5000);
    });
    snap->setShortcut(QKeySequence::Save);
    file->addAction(tr("Open the snapshots folder"), this, [] {
        QDir().mkpath(snapshotFolder());
        QDesktopServices::openUrl(QUrl::fromLocalFile(snapshotFolder()));
    });
    file->addSeparator();
    file->addAction(tr("Quit"), QKeySequence::Quit, this, &QWidget::close);

    QMenu* screensMenu = menuBar()->addMenu(tr("&Screens"));
    screensMenu->addAction(tr("New virtual screen"), QKeySequence::New, this, [this] { select(addScreen()); });
    screensMenu->addAction(tr("Show the selected picture full screen"), this, [this] {
        if (!m_selected.isEmpty()) showOutput(m_selected, true);
    });
    screensMenu->addAction(tr("Open the selected picture in a window"), QKeySequence(QStringLiteral("Ctrl+W")), this, [this] {
        if (!m_selected.isEmpty()) openWindow(m_selected);
    });
    screensMenu->addAction(tr("Close all the outputs"), this, [this] {
        const auto names = m_outputs.keys();
        for (const QString& n : names) showOutput(n, false);
    });
    screensMenu->addSeparator();
    screensMenu->addAction(tr("Open the virtual screens file"), this, [this] {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(m_options.screensPath).absolutePath()));
    });

    QMenu* view = menuBar()->addMenu(tr("&View"));
    const QStringList fits = {tr("Fit"), tr("Fill"), tr("Pixel for pixel (1:1)")};
    for (int i = 0; i < fits.size(); ++i) {
        QAction* a = view->addAction(fits[i], this, [this, i] {
            m_fit->setCurrent(i);
            m_view->setFit(FrameView::Fit(i));
        });
        a->setShortcut(QKeySequence(QStringLiteral("Ctrl+%1").arg(i + 1)));
    }
    view->addSeparator();
    QAction* safe = view->addAction(tr("Safe areas"), this, [this] { m_safe->toggle(); });
    safe->setShortcut(QKeySequence(Qt::Key_S));
    QAction* freeze = view->addAction(tr("Freeze"), this, [this] { m_freeze->toggle(); });
    freeze->setShortcut(QKeySequence(Qt::Key_Space));

    QMenu* help = menuBar()->addMenu(tr("&Help"));
    help->addAction(tr("How Flow uses the virtual screens"), this, [this] {
        QMessageBox::information(
            this, tr("Virtual screens and Flow"),
            tr("<p>A virtual screen is a screen that exists only in Flow Spout Viewer.</p>"
               "<p>In Flow open <b>Output</b>, choose an output and in its connector menu pick "
               "<b>Spout · virtual screen</b> and the screen by its name. Flow sends the output there through Spout, "
               "on the graphics card, at the screen's size.</p>"
               "<p>Here the screen shows in the list with the <i>VIRTUAL</i> tag: look at it in the window or put it "
               "full screen on a monitor with F11.</p>"
               "<p>Any other Spout sender of this computer (TouchDesigner, Resolume, OBS...) shows in the list too.</p>"));
    });
    help->addAction(tr("About Flow Spout Viewer"), this, [this] {
        QMessageBox::about(this, tr("Flow Spout Viewer"),
                           tr("<p><b>Flow Spout Viewer %1</b></p><p>Spout senders and virtual screens for Flow.</p>"
                              "<p>© 2026 Luca Zanutto x FLOW</p>"
                              "<p>Spout 2 SDK © Lynn Jarvis, BSD licence (spout.zeal.co). "
                              "Qt © The Qt Company, LGPL 3.</p>")
                               .arg(QStringLiteral(FSV_VERSION)));
    });
}

// --- senders ------------------------------------------------------------------------

bool MainWindow::isVirtual(const QString& name) const {
    return std::any_of(m_screens.begin(), m_screens.end(), [&](const VirtualScreen& s) { return s.name == name; });
}

VirtualScreen* MainWindow::screen(const QString& name) {
    for (auto& s : m_screens) {
        if (s.name == name) return &s;
    }
    return nullptr;
}

SenderInfo MainWindow::info(const QString& name) const {
    for (const auto& s : m_senders) {
        if (s.name == name) return s;
    }
    return {};
}

bool MainWindow::active(const QString& name) const {
    return m_states.value(name, -1) == int(Receiver::Result::NewFrame) && m_lastFrameMs.contains(name) &&
           m_clock.elapsed() - m_lastFrameMs.value(name) < kIdleMs;
}

int MainWindow::senderRows() const { return m_list->count(); }

void MainWindow::refreshSenders() {
    const QVector<SenderInfo> now = m_backend->senders();
    m_senders = now;
    rebuildList();
    updateWanted();
}

void MainWindow::rebuildList() {
    // The rows: the virtual screens, then the senders that are not one.
    QStringList names;
    for (const auto& s : m_screens) names << s.name;
    for (const auto& s : m_senders) {
        if (isVirtual(s.name)) continue;
        if (!m_showIdle->isChecked() && !active(s.name) && s.name != m_selected) continue;
        names << s.name;
    }
    bool same = m_list->count() == names.size();
    for (int i = 0; same && i < names.size(); ++i) same = m_list->item(i)->data(NameRole).toString() == names[i];
    if (!same) {
        const QSignalBlocker block(m_list);
        m_list->clear();
        for (const QString& n : names) {
            auto* item = new QListWidgetItem;
            item->setData(NameRole, n);
            m_list->addItem(item);
            if (n == m_selected) m_list->setCurrentItem(item);
        }
    }
    for (int i = 0; i < m_list->count(); ++i) updateItem(m_list->item(i));

    int activeCount = 0;
    for (const auto& s : m_senders) activeCount += active(s.name) ? 1 : 0;
    m_countLabel->setText((m_senders.size() == 1 ? tr("1 sender") : tr("%1 senders").arg(m_senders.size())) + QStringLiteral(" · ") +
                          tr("%1 active").arg(activeCount));
}

void MainWindow::updateItem(QListWidgetItem* item) {
    const QString name = item->data(NameRole).toString();
    const bool virt = isVirtual(name);
    const SenderInfo si = info(name);
    const bool here = !si.name.isEmpty();
    const int st = m_states.value(name, -1);
    int state = 1;
    if (st == int(Receiver::Result::Unsupported)) state = 2;
    else if (here && active(name)) state = 0;
    QString detail, rate;
    if (virt) {
        const VirtualScreen* s = screen(name);
        detail = sizeText(s->width, s->height);
        rate = here && state == 0 ? tr("receiving from Flow · %1").arg(fpsText(m_senderFps.value(name)))
                                  : tr("waiting for Flow");
        if (here && si.width > 0 && (si.width != s->width || si.height != s->height)) {
            rate = tr("Flow sends %1").arg(sizeText(si.width, si.height));
        }
    } else {
        detail = sizeText(si.width, si.height) + QStringLiteral(" · ") + formatName(si.format);
        if (state == 0) rate = fpsText(m_senderFps.value(name));
        else if (state == 2) rate = tr("%1: not readable in this version").arg(formatName(si.format));
        else if (m_lastFrameMs.contains(name))
            rate = tr("idle · last frame %1 s ago").arg((m_clock.elapsed() - m_lastFrameMs.value(name)) / 1000);
        else rate = tr("idle");
    }
    item->setData(DetailRole, detail);
    item->setData(RateRole, rate);
    item->setData(VirtualRole, virt);
    item->setData(StateRole, state);
    const QImage thumb = m_thumbs.value(name);
    if (!thumb.isNull() && item->data(Qt::UserRole + 20).toLongLong() != thumb.cacheKey()) {
        item->setData(Qt::DecorationRole, QPixmap::fromImage(thumb));
        item->setData(Qt::UserRole + 20, thumb.cacheKey());
    }
    item->setToolTip(name);
}

void MainWindow::updateWanted() {
    QStringList full, thumbs;
    if (!m_selected.isEmpty()) full << m_selected;
    for (auto it = m_outputs.begin(); it != m_outputs.end(); ++it) {
        if (it.value() && !it.value()->onGpu() && !full.contains(it.key())) full << it.key();
    }
    for (const auto& s : m_screens) thumbs << s.name;
    for (const auto& s : m_senders) {
        if (!thumbs.contains(s.name)) thumbs << s.name;
    }
    QMetaObject::invokeMethod(m_hub, [hub = m_hub, full, thumbs] { hub->setWanted(full, thumbs); }, Qt::QueuedConnection);
}

void MainWindow::select(const QString& sender) {
    if (sender.isEmpty()) return;
    const bool changed = sender != m_selected;
    m_selected = sender;
    if (changed) {
        m_stats.remove(sender);
        m_view->clearImage();
        m_histogram->clear();
    }
    for (int i = 0; i < m_list->count(); ++i) {
        if (m_list->item(i)->data(NameRole).toString() == sender && m_list->currentItem() != m_list->item(i)) {
            const QSignalBlocker block(m_list);
            m_list->setCurrentRow(i);
        }
    }
    const VirtualScreen* s = screen(sender);
    m_viewTitle->setText(s ? tr("%1 · virtual screen").arg(sender) : sender);
    if (s) m_view->setPlaceholder(tr("Waiting for Flow"), tr("In Flow: Output › Spout · virtual screen › %1 (%2)").arg(sender, sizeText(s->width, s->height)));
    else m_view->setPlaceholder(tr("No frames from %1").arg(sender), tr("The sender is closed or does not send"));
    updateScreenEditor();
    updateFullscreenControls();
    updateWanted();
    updateCards();
}

void MainWindow::onFrame(const QString& sender, const Frame& frame) {
    m_hub->ack();
    const qint64 now = m_clock.elapsed();
    m_lastFrameMs[sender] = now;
    m_stats[sender].add(double(m_clock.nsecsElapsed()) / 1e6, frame.senderFrame);
    if (frame.senderFps > 0) m_senderFps[sender] = frame.senderFps;
    if (auto w = m_outputs.value(sender)) {
        w->setSenderFps(m_senderFps.value(sender));
        w->setImage(frame.image);
    }
    if (sender != m_selected || m_frozen) return;
    m_view->setImage(frame.image);
    const FrameStats& st = m_stats[sender];
    m_view->setOverlayText(QStringLiteral("%1\n%2 · %3").arg(sender, sizeText(frame.image.width(), frame.image.height()), fpsText(st.fps())));
    if (now - m_lastHistogram > 250) {
        m_lastHistogram = now;
        m_histogram->setHistogram(histogram(frame.image, frame.image.width() > 2000 ? 8 : 4));
    }
}

void MainWindow::onThumbnail(const QString& sender, const QImage& image, double senderFps) {
    m_thumbs[sender] = image;
    if (senderFps > 0) m_senderFps[sender] = senderFps;
    m_lastFrameMs[sender] = std::max(m_lastFrameMs.value(sender), m_clock.elapsed());
    // Senders shown only as thumbnails: their rate from the counter they send.
    for (int i = 0; i < m_list->count(); ++i) {
        if (m_list->item(i)->data(NameRole).toString() == sender) updateItem(m_list->item(i));
    }
}

void MainWindow::onState(const QString& sender, int state) {
    m_states[sender] = state;
    if (state == int(Receiver::Result::NoSender)) m_thumbs.remove(sender);
    if (sender == m_selected && state != int(Receiver::Result::NewFrame) && !m_frozen) {
        m_view->clearImage();
        m_histogram->clear();
        if (state == int(Receiver::Result::Unsupported)) {
            const SenderInfo si = info(sender);
            m_view->setPlaceholder(tr("%1 cannot be shown yet").arg(formatName(si.format)),
                                   tr("This version reads senders of 8 and 10 bits per channel"));
        }
    }
    rebuildList();
}

void MainWindow::updateCards() {
    const QString name = m_selected;
    const SenderInfo si = info(name);
    const VirtualScreen* vs = screen(name);
    const FrameStats st = m_stats.value(name);
    const bool live = active(name);
    if (si.width > 0) {
        const int g = std::gcd(si.width, si.height);
        m_cardSize->setValue(sizeText(si.width, si.height),
                             QStringLiteral("%1:%2 · %3").arg(si.width / g).arg(si.height / g).arg(formatName(si.format)));
    } else if (vs) {
        m_cardSize->setValue(sizeText(vs->width, vs->height), tr("virtual screen, no sender yet"));
    } else {
        m_cardSize->setValue(QStringLiteral("–"), tr("no sender"));
    }
    QString lock;
    if (vs) {
        const double r = screens::lockedRate(vs->fps, m_senderFps.value(name));
        lock = r > 0 ? tr(" · outputs locked %1").arg(fpsText(r)) : QString();
    }
    if (live) {
        m_cardFps->setValue(fpsText(st.fps()), tr("sender %1 · jitter %2 ms").arg(fpsText(m_senderFps.value(name))).arg(st.jitterMs(), 0, 'f', 1) + lock);
    } else {
        m_cardFps->setValue(QStringLiteral("–"), m_frozen ? tr("frozen") : tr("no frames"));
    }
    m_cardDropped->setValue(QString::number(st.dropped()), tr("frames the sender made, not received"),
                            st.dropped() > 0 ? colors::warning() : QColor());
    m_cardFrame->setValue(st.lastSenderFrame() >= 0 ? QLocale().toString(st.lastSenderFrame()) : QStringLiteral("–"),
                          st.lastSenderFrame() >= 0 ? tr("the sender's frame counter") : tr("the sender does not count frames"));
    if (vs) m_cardSource->setValue(tr("Flow"), live ? tr("virtual screen, receiving") : tr("virtual screen, waiting"));
    else m_cardSource->setValue(m_options.demo ? tr("Demo") : tr("Spout"), m_backend->name());
}

void MainWindow::updateStatus() {
    m_statusReceiving->setObjectName(active(m_selected) ? "ok" : "");
    m_statusReceiving->setText(active(m_selected) ? tr("● receiving %1").arg(m_selected) : tr("○ %1: no frames").arg(m_selected));
    m_statusReceiving->style()->unpolish(m_statusReceiving);
    m_statusReceiving->style()->polish(m_statusReceiving);
    int n = 0;
    for (const auto& s : m_senders) n += active(s.name) ? 1 : 0;
    m_statusCount->setText(tr("%1 active senders").arg(n));
    const qint64 s = m_clock.elapsed() / 1000;
    m_statusUptime->setText(tr("Uptime %1:%2:%3").arg(s / 3600, 2, 10, QLatin1Char('0')).arg((s / 60) % 60, 2, 10, QLatin1Char('0')).arg(s % 60, 2, 10, QLatin1Char('0')));
    // The idle senders' "last frame" times move on.
    static int tick = 0;
    if (++tick % 4 == 0) rebuildList();
}

// --- virtual screens ------------------------------------------------------------------

void MainWindow::saveScreens() {
    QString error;
    if (!screens::save(m_options.screensPath, m_screens, &error)) {
        statusBar()->showMessage(tr("The virtual screens could not be saved: %1").arg(error), 8000);
    }
}

QString MainWindow::addScreen() {
    VirtualScreen s;
    // Not the name of a sender already there either.
    QVector<VirtualScreen> taken = m_screens;
    for (const auto& si : m_senders) taken.push_back({si.name});
    s.name = screens::freeName(taken);
    m_screens.push_back(s);
    saveScreens();
    refreshSenders();
    updateScreenEditor();
    return s.name;
}

void MainWindow::removeScreen(const QString& name) {
    showOutput(name, false);
    m_screens.erase(std::remove_if(m_screens.begin(), m_screens.end(), [&](const VirtualScreen& s) { return s.name == name; }),
                    m_screens.end());
    saveScreens();
    if (m_selected == name) m_selected.clear();
    refreshSenders();
    if (m_selected.isEmpty() && m_list->count() > 0) select(m_list->item(0)->data(NameRole).toString());
    updateScreenEditor();
}

bool MainWindow::renameScreen(const QString& from, const QString& to) {
    const QString name = screens::cleanName(to);
    if (name.isEmpty()) return false;
    for (const auto& s : m_screens) {
        if (s.name != from && s.name.compare(name, Qt::CaseInsensitive) == 0) return false;
    }
    for (const auto& s : m_senders) {
        if (s.name == name) return false;
    }
    VirtualScreen* s = screen(from);
    if (!s) return false;
    OutputWindow* old = m_outputs.value(from);
    const bool wasOut = old != nullptr;
    const bool wasFull = old && old->isFull();
    if (wasOut) {
        s->window = old->windowGeometry();
        showOutput(from, false);
    }
    s->name = name;
    saveScreens();
    if (m_selected == from) m_selected = name;
    refreshSenders();
    select(name);
    if (wasOut) {
        if (wasFull) showOutput(name, true);
        else openWindow(name);
    }
    return true;
}

void MainWindow::resizeScreen(const QString& name, int width, int height) {
    VirtualScreen* s = screen(name);
    if (!s || (s->width == width && s->height == height)) return;
    s->width = std::clamp(width, 16, 16384);
    s->height = std::clamp(height, 16, 16384);
    saveScreens();
    rebuildList();
    select(name);
}

void MainWindow::updateScreenEditor() {
    {
        const QSignalBlocker block(m_screenList);
        m_screenList->clear();
        for (const auto& s : m_screens) {
            auto* item = new QListWidgetItem(s.name);
            m_screenList->addItem(item);
            if (s.name == m_selected) m_screenList->setCurrentItem(item);
        }
    }
    const VirtualScreen* s = screen(m_selected);
    m_screenEditor->setEnabled(s != nullptr);
    m_removeScreen->setEnabled(s != nullptr);
    if (s) {
        m_screenName->setText(s->name);
        const QSignalBlocker b1(m_screenWidth), b2(m_screenHeight), b3(m_screenPreset);
        m_screenWidth->setValue(s->width);
        m_screenHeight->setValue(s->height);
        int preset = m_screenPreset->count() - 1;
        for (int i = 0; i < m_screenPreset->count(); ++i) {
            if (m_screenPreset->itemData(i).toSize() == QSize(s->width, s->height)) preset = i;
        }
        m_screenPreset->setCurrentIndex(preset);
        const QSignalBlocker b4(m_screenFps);
        int fi = 0;
        for (int i = 0; i < m_screenFps->count(); ++i) {
            if (std::abs(m_screenFps->itemData(i).toDouble() - s->fps) < 1e-6) fi = i;
        }
        m_screenFps->setCurrentIndex(fi);
        m_flowHint->setText(tr("In Flow: <b>Output</b> › connector › <b>Spout · virtual screen</b> › <b>%1</b>").arg(s->name.toHtmlEscaped()));
    } else {
        m_screenName->clear();
        m_flowHint->setText(m_screens.isEmpty() ? tr("Make a virtual screen: Flow lists it among its outputs and sends its picture here.")
                                                : tr("Choose a virtual screen in the list to change it."));
    }
}

// --- full screen ------------------------------------------------------------------------

void MainWindow::updateFullscreenControls() {
    const VirtualScreen* vs = screen(m_selected);
    QString want = vs ? vs->monitor : QString();
    if (auto w = m_outputs.value(m_selected); w && w->isFull() && w->screen()) want = w->screen()->name();
    {
        const QSignalBlocker block(m_monitor);
        m_monitor->clear();
        const auto list = QGuiApplication::screens();
        for (int i = 0; i < list.size(); ++i) {
            QScreen* sc = list[i];
            const QSize px = sc->size() * sc->devicePixelRatio();
            QString text = QStringLiteral("%1 · %2").arg(i + 1).arg(sizeText(px.width(), px.height()));
            if (sc == QGuiApplication::primaryScreen()) text += tr(" · main");
            m_monitor->addItem(text, sc->name());
        }
        if (!want.isEmpty() && m_monitor->findData(want) < 0) m_monitor->addItem(tr("%1 (not connected)").arg(want), want);
        int idx = want.isEmpty() ? -1 : m_monitor->findData(want);
        if (idx < 0) idx = list.size() > 1 ? 1 : 0; // a second monitor, when there is one
        m_monitor->setCurrentIndex(idx);
    }
    OutputWindow* out = m_outputs.value(m_selected);
    const bool on = out && out->isFull();
    m_windowButton->setText(out && !out->isFull() ? tr("Close its window (Ctrl+W)") : tr("Open in a window (Ctrl+W)"));
    m_windowButton->setEnabled(!m_selected.isEmpty());
    m_fullTarget->setText(m_selected.isEmpty() ? tr("nothing selected") : m_selected);
    m_fullButton->setChecked(on);
    m_fullButton->setText(on ? tr("Close full screen (F11)") : tr("Show full screen (F11)"));
    m_fullButton->setEnabled(!m_selected.isEmpty());
}

OutputWindow* MainWindow::output(const QString& sender) { return m_outputs.value(sender); }

OutputWindow* MainWindow::outputWindow(const QString& sender) const { return m_outputs.value(sender); }

QStringList MainWindow::outputs() const {
    QStringList out;
    for (auto it = m_outputs.begin(); it != m_outputs.end(); ++it) {
        if (it.value()) out << it.key();
    }
    return out;
}

OutputWindow* MainWindow::makeOutput(const QString& sender) {
    if (auto w = m_outputs.value(sender)) return w;
    auto* win = new OutputWindow(sender, m_gpu->isChecked());
    connect(win, &OutputWindow::closed, this, [this](const QString& name) {
        m_outputs.remove(name);
        if (VirtualScreen* s = screen(name)) {
            s->fullscreen = false;
            s->windowed = false;
            saveScreens();
        }
        updateFullscreenControls();
        updateWanted();
    });
    connect(win, &OutputWindow::placeChanged, this, &MainWindow::outputPlaced);
    m_outputs.insert(sender, win);
    if (const VirtualScreen* vs = screen(sender)) {
        win->setRate(screens::lockedRate(vs->fps, m_senderFps.value(sender)));
        win->setFit(FrameView::Fit(m_fit->current()));
        win->rememberWindow(vs->window);
    }
    if (!win->onGpu() && sender == m_selected && !m_view->image().isNull()) win->setImage(m_view->image());
    if (m_gpu->isChecked() && !win->onGpu() && QGuiApplication::platformName() == QLatin1String("windows"))
        statusBar()->showMessage(tr("No DirectX 11 for %1: drawn with the CPU").arg(sender), 6000);
    updateWanted();
    return win;
}

void MainWindow::outputPlaced(const QString& sender) {
    OutputWindow* w = m_outputs.value(sender);
    VirtualScreen* s = screen(sender);
    if (w && s) {
        s->fullscreen = w->isFull();
        s->windowed = !w->isFull();
        if (!w->windowGeometry().isEmpty()) s->window = w->windowGeometry();
        if (w->isFull() && w->screen()) s->monitor = w->screen()->name();
        // Moving a window sends many of these: saved once it stops.
        if (!m_saveTimer) {
            m_saveTimer = new QTimer(this);
            m_saveTimer->setSingleShot(true);
            connect(m_saveTimer, &QTimer::timeout, this, &MainWindow::saveScreens);
        }
        m_saveTimer->start(500);
    }
    updateFullscreenControls();
}

void MainWindow::openWindow(const QString& sender) {
    if (sender.isEmpty()) return;
    OutputWindow* w = makeOutput(sender);
    QRect r;
    if (const VirtualScreen* vs = screen(sender)) r = vs->window;
    w->showWindow(r);
    w->activateWindow();
    updateFullscreenControls();
}

void MainWindow::showOutput(const QString& sender, bool on) {
    if (on) {
        QScreen* target = nullptr;
        QString monitor = sender == m_selected ? m_monitor->currentData().toString() : QString();
        if (const VirtualScreen* vs = screen(sender); vs && monitor.isEmpty()) monitor = vs->monitor;
        for (QScreen* sc : QGuiApplication::screens()) {
            if (sc->name() == monitor) target = sc;
        }
        if (!target) {
            const auto list = QGuiApplication::screens();
            target = list.size() > 1 ? list[1] : QGuiApplication::primaryScreen();
        }
        makeOutput(sender)->showOn(target);
    } else if (auto w = m_outputs.value(sender)) {
        w->close(); // closed() forgets it
    }
    updateFullscreenControls();
    updateWanted();
}

void MainWindow::updateRates() {
    for (auto it = m_outputs.begin(); it != m_outputs.end(); ++it) {
        OutputWindow* w = it.value();
        if (!w) continue;
        const VirtualScreen* vs = screen(it.key());
        double sender = w->senderFps();
        if (sender <= 0) sender = m_senderFps.value(it.key());
        // Only the virtual screens are locked; any other sender keeps its own timing.
        w->setRate(vs ? screens::lockedRate(vs->fps, sender) : 0);
    }
}

void MainWindow::setScreenFps(const QString& name, double fps) {
    VirtualScreen* s = screen(name);
    if (!s) return;
    s->fps = fps <= 0 ? 0 : std::clamp(fps, 1.0, 240.0);
    saveScreens();
    updateRates();
    updateScreenEditor();
    updateCards();
}

// --- snapshot ------------------------------------------------------------------------------

QString MainWindow::snapshot() {
    const QImage img = m_view->image();
    if (img.isNull()) return {};
    QDir().mkpath(snapshotFolder());
    QString base = m_selected;
    base.replace(QRegularExpression(QStringLiteral("[\\\\/:*?\"<>|]")), QStringLiteral("_"));
    const QString file = QStringLiteral("%1/%2 %3.png").arg(snapshotFolder(), base, QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH.mm.ss")));
    return img.save(file) ? file : QString();
}

} // namespace flowspout::app
