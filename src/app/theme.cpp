/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#include "theme.h"

#include <QApplication>
#include <QPalette>
#include <QStyleFactory>

// The pictures of the style live in a static library: they must be registered.
static void initResources() { Q_INIT_RESOURCE(flow_spout_viewer); }

namespace flowspout::app {

namespace {

// Flow's look, the same style sheet as Flow Producer (src/apps/flow_producer/
// theme.cpp in Flow), with the few parts of Flow Spout Viewer at the end.
constexpr const char* kStyle = R"(
* { outline: 0; }
QMainWindow { background: #0b0d11; }
QMainWindow::separator { background: #0b0d11; width: 6px; height: 6px; }
QMainWindow::separator:hover { background: #2a4f8c; }


QMenuBar { background: #16191f; border-bottom: 1px solid #0d0f13; padding: 2px 4px; }
QMenuBar::item { padding: 4px 10px; border-radius: 6px; background: transparent; }
QMenuBar::item:selected { background: #2e3440; }
QMenu { background: #1f232b; border: 1px solid #2c3f60; padding: 5px; border-radius: 10px; }
QMenu::item { padding: 5px 26px 5px 22px; border-radius: 6px; }
QMenu::item:selected { background: #3d8bfd; color: white; }
QMenu::item:disabled { color: #5c6370; }
QMenu::separator { height: 1px; background: #343a47; margin: 4px 8px; }
QMenu::indicator { width: 14px; height: 14px; left: 4px; }

QToolTip { background: #262b35; color: #e7eaf0; border: 1px solid #3d8bfd; padding: 5px 8px; border-radius: 7px; }
QStatusBar { background: #16191f; border-top: 1px solid #0d0f13; }
QStatusBar::item { border: none; }

/* Buttons. */
QPushButton { background: #2e3440; border: 1px solid #3a4150; border-radius: 8px; padding: 5px 14px; }
QPushButton:hover { background: #363d4b; border-color: #4a5366; }
QPushButton:pressed { background: #252a33; }
QPushButton:checked { background: #1d3a66; border-color: #3d8bfd; }
QPushButton:default { background: #3d8bfd; border-color: #3d8bfd; color: white; }
QPushButton:default:hover { background: #5a9dff; }
QPushButton:disabled { color: #5c6370; background: #242830; border-color: #2c313b; }
QToolButton { border: 1px solid transparent; border-radius: 6px; padding: 2px 5px; }
QToolButton:hover { background: #2e3440; border-color: #3a4150; }
QToolButton:pressed { background: #252a33; }
QToolButton:checked { background: #1d3a66; border-color: #2f6fd0; }
QToolButton:disabled { color: #4f5662; }
/* A button with a menu next to it (Import): the arrow sits in its own part of the button. */
QToolButton[popupMode="1"] { padding-right: 20px; }
QToolButton[popupMode="2"] { padding-right: 20px; }
QToolButton::menu-button { border: none; border-left: 1px solid #343a47; width: 16px;
    border-top-right-radius: 6px; border-bottom-right-radius: 6px; }
QToolButton::menu-button:hover { background: #363d4b; }
QToolButton::menu-arrow, QToolButton::menu-indicator { image: url(:/fsv/arrow-down.png); width: 10px; height: 6px; }
QToolButton::menu-indicator { subcontrol-origin: padding; subcontrol-position: center right; right: 4px; }
QToolButton::menu-arrow:open { top: 1px; }
QComboBox::down-arrow { image: url(:/fsv/arrow-down.png); width: 10px; height: 6px; }

/* Dialogs: the window colour of Flow, its buttons and fields. */
QDialog, QMessageBox, QInputDialog, QFileDialog, QColorDialog, QProgressDialog { background: #16191f; }
QDialog QLabel { background: transparent; }


/* The slider under a number field while it is being edited. */

/* Fields. */
QLineEdit, QAbstractSpinBox, QComboBox, QPlainTextEdit, QTextEdit {
    background: #13161b; border: 1px solid #2f3541; border-radius: 7px; padding: 3px 7px;
    selection-background-color: #3d8bfd; }
QLineEdit:hover, QAbstractSpinBox:hover, QComboBox:hover { border-color: #414959; }
QLineEdit:focus, QAbstractSpinBox:focus, QComboBox:focus, QPlainTextEdit:focus { border-color: #3d8bfd; }
QLineEdit:disabled, QAbstractSpinBox:disabled, QComboBox:disabled { color: #5c6370; background: #191c22; }
QAbstractSpinBox::up-button, QAbstractSpinBox::down-button { width: 14px; border: none; background: transparent; }
QAbstractSpinBox::up-button:hover, QAbstractSpinBox::down-button:hover { background: #2e3440; }
QComboBox::drop-down { border: none; width: 18px; }
QComboBox QAbstractItemView { background: #1f232b; border: 1px solid #343a47; selection-background-color: #3d8bfd; }
QCheckBox, QRadioButton { spacing: 6px; }
QCheckBox::indicator, QRadioButton::indicator { width: 14px; height: 14px; border: 1px solid #4a5366;
    background: #13161b; }
QCheckBox::indicator { border-radius: 4px; }
QRadioButton::indicator { border-radius: 7px; }
QCheckBox::indicator:hover, QRadioButton::indicator:hover { border-color: #3d8bfd; }
QCheckBox::indicator:disabled, QRadioButton::indicator:disabled { background: #191c22; border-color: #2c313b; }
QCheckBox::indicator:checked:disabled { background: #2a3a55; border-color: #2a3a55; }
QCheckBox::indicator:checked { background: #3d8bfd; border-color: #3d8bfd;
    image: url(:/fsv/check.png); }
QRadioButton::indicator:checked { background: qradialgradient(cx:0.5, cy:0.5, radius:0.5, fx:0.5, fy:0.5,
    stop:0 white, stop:0.35 white, stop:0.45 #3d8bfd, stop:1 #3d8bfd); border-color: #3d8bfd; }
QSlider::groove:horizontal { height: 4px; background: #2e3440; border-radius: 2px; }
QSlider::sub-page:horizontal { background: #3d8bfd; border-radius: 2px; }
QSlider::handle:horizontal { background: #e7eaf0; width: 12px; height: 12px; margin: -5px 0; border-radius: 6px; }

/* Lists, trees and tables. */
QAbstractItemView { background: #171a20; alternate-background-color: #1b1f26; border: none;
    selection-background-color: #23406e; selection-color: white; }
QAbstractItemView::item { padding: 2px 4px; }
QAbstractItemView::item:hover { background: #222833; }
QAbstractItemView::item:selected { background: #23406e; }
QAbstractItemView::item:selected:active { background: #2b5aa3; }
QHeaderView::section { background: #20242c; color: #98a0ae; border: none; border-right: 1px solid #13161b;
    border-bottom: 1px solid #13161b; padding: 4px 6px; font-weight: 600; }
QTableCornerButton::section { background: #20242c; border: none; }

/* Tabs: the dock tabs at the bottom and the tabs inside windows. */
QTabWidget::pane { border: 1px solid #2a2f3a; border-radius: 8px; top: -1px; }
QTabBar { background: transparent; }
QTabBar::tab { background: transparent; color: #98a0ae; padding: 4px 12px; margin: 3px 2px;
    border: 1px solid transparent; border-radius: 8px; }
QTabBar::tab:hover { color: #e7eaf0; background: #1c2433; }
QTabBar::tab:selected { color: white; background: #1f3a66; border-color: #3d8bfd; }

/* Scroll bars: thin, rounded, quiet until used. */
QScrollBar:vertical { background: transparent; width: 10px; margin: 0; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 0; }
QScrollBar::handle { background: #3a4150; border-radius: 3px; margin: 2px; }
QScrollBar::handle:hover { background: #4f5a6e; }
QScrollBar::handle:vertical { min-height: 24px; }
QScrollBar::handle:horizontal { min-width: 24px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

QSplitter::handle { background: #0d0f13; }
QSplitter::handle:hover { background: #3d8bfd; }
QProgressBar { background: #13161b; border: 1px solid #2f3541; border-radius: 6px; text-align: center; }
QProgressBar::chunk { background: #3d8bfd; border-radius: 5px; }
QGroupBox { border: 1px solid #2a2f3a; border-radius: 10px; margin-top: 10px; padding-top: 6px; }
QGroupBox::title { subcontrol-origin: margin; left: 8px; padding: 0 4px; color: #98a0ae; }

QToolButton#sectionHeader { font-weight: bold; text-align: left; padding: 5px 8px; margin-top: 2px;
    border: 1px solid #253552; border-radius: 8px; color: #d6e2f5;
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #1d2c47, stop:1 #182234); }
QToolButton#sectionHeader:hover { border-color: #3d8bfd; }
QToolButton#sectionHeader:checked { border-color: #2c4a7a; }
QWidget#panelToolbar { background: #1b1f26; border-bottom: 1px solid #0d0f13; }
QLabel#hint { color: #98a0ae; }


/* Flow Spout Viewer: panels as cards, their headers, the sections of the settings. */
QFrame#pane { background: #171a20; border: 1px solid #1e222a; border-radius: 10px; }
QWidget#paneHead { background: #1b1f26; border-bottom: 1px solid #0d0f13;
    border-top-left-radius: 10px; border-top-right-radius: 10px; }
QWidget#paneFoot { background: #1b1f26; border-top: 1px solid #0d0f13;
    border-bottom-left-radius: 10px; border-bottom-right-radius: 10px; }
QLabel#paneTitle { color: #8fbaff; font-weight: 600; }
QLabel#section { font-weight: bold; padding: 5px 8px; margin-top: 4px; border: 1px solid #253552; border-radius: 8px;
    color: #d6e2f5; background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #1d2c47, stop:1 #182234); }
QLabel#dropHint { color: #5c6370; border: 1px dashed #343a47; border-radius: 8px; padding: 6px; }
QLabel#muted { color: #98a0ae; }
QLabel#timecodeDim { color: #98a0ae; }
QWidget#settingsBody { background: transparent; }
/* Segmented buttons: Source / Output / Split, the sound choice. */
QWidget#segment { background: #13161b; border: 1px solid #2f3541; border-radius: 8px; }
QToolButton#segButton { color: #98a0ae; border: 1px solid transparent; border-radius: 6px; padding: 3px 10px; }
QToolButton#segButton:hover { color: #e7eaf0; background: #1c2433; }
QToolButton#segButton:checked { color: white; background: #1f3a66; border-color: #3d8bfd; }
QToolButton#play { background: #3d8bfd; border: 1px solid #3d8bfd; border-radius: 8px; padding: 3px 8px; }
QToolButton#play:hover { background: #5a9dff; }
QStatusBar QLabel { color: #98a0ae; padding: 0 8px; }
QStatusBar QLabel#ok { color: #3ccb7f; }
QStatusBar QLabel#bad { color: #f2555a; }
QComboBox QAbstractItemView::item:disabled { color: #8fbaff; }
/* Devices, monitor, numbers. */
QWidget#subHead { background: #1b1f26; border-top: 1px solid #0d0f13; border-bottom: 1px solid #0d0f13; }
QLabel#deviceGlyph { background: #20242c; border: 1px solid #2f3541; border-radius: 8px; color: #8fbaff; font-size: 15px; }
QLabel#deviceName { color: #e7eaf0; font-weight: 600; }
QLabel#ledLabel { color: #5c6370; font-size: 10px; font-weight: 600; }
QPlainTextEdit#monitor { background: #101216; border: none; border-radius: 0; color: #c9d1dc;
    font-family: "Cascadia Mono", "Consolas", "DejaVu Sans Mono", monospace; font-size: 12px; }
QFrame#statCard { background: #13161b; border: 1px solid #262b35; border-radius: 9px; }
QLabel#bigValue { color: #e7eaf0; font-size: 24px; font-weight: 600; }
QListWidget#deviceList, QTableWidget#clientTable, QTableWidget#portTable { background: #171a20; border: none; }
QListWidget#deviceList::item { border-bottom: 1px solid #1f232b; padding: 0; }
QListWidget#deviceList::item:hover { background: #1c2129; }
QListWidget#deviceList::item:selected { background: #1d2c47; }
QTableWidget#portTable::item, QTableWidget#clientTable::item { border-bottom: 1px solid #1f232b; }
QPushButton#primary { background: #3d8bfd; border: 1px solid #3d8bfd; color: white; font-weight: 600; }
QPushButton#primary:hover { background: #5a9dff; }
QPushButton#danger { background: #2a1a1d; border: 1px solid #5a2a30; color: #ff8a8e; }
QPushButton#danger:hover { background: #3a1f24; border-color: #f2555a; }
QPushButton#danger:disabled { background: #1d1f24; border-color: #2c313b; color: #5c6370; }
/* Flow Spout Viewer. */
QLabel#cardCaption { color: #aab1bd; font-size: 11px; font-weight: 600; }
QLabel#cardSub { color: #7d8593; font-size: 11px; }
QLabel#tagVirtual { color: #c7b3ff; background: #2a1d4a; border: 1px solid #6d4fd0; border-radius: 5px;
    font-size: 10px; font-weight: 700; padding: 0 5px; }
QListWidget#senderList { background: #171a20; border: none; }
QListWidget#senderList::item { border-bottom: 1px solid #1f232b; padding: 0; }
QListWidget#senderList::item:hover { background: #1c2129; }
QListWidget#senderList::item:selected { background: #1d2c47; }
QListWidget#screenList { background: #13161b; border: 1px solid #262b35; border-radius: 8px; }
QToolButton#toggleButton { background: #2e3440; border: 1px solid #3a4150; border-radius: 8px; padding: 3px 10px; }
QToolButton#toggleButton:hover { background: #363d4b; }
QToolButton#toggleButton:checked { background: #1d3a66; border-color: #3d8bfd; color: white; }
QLabel#flowHint { color: #98a0ae; background: #13161b; border: 1px dashed #343a47; border-radius: 8px; padding: 6px 8px; }
)";

} // namespace

namespace colors {
QColor accent() { return {61, 139, 253}; }
QColor title() { return {143, 186, 255}; }
QColor text() { return {231, 234, 240}; }
QColor muted() { return {152, 160, 174}; }
QColor faint() { return {92, 99, 112}; }
QColor canvas() { return {17, 19, 24}; }
QColor surface() { return {23, 26, 32}; }
QColor field() { return {19, 22, 27}; }
QColor border() { return {47, 53, 65}; }
QColor selection() { return {35, 64, 110}; }
QColor success() { return {60, 203, 127}; }
QColor warning() { return {245, 165, 36}; }
QColor danger() { return {242, 85, 90}; }
QColor cyan() { return {34, 211, 238}; }
QColor violet() { return {139, 92, 246}; }
QColor logoDark() { return {13, 17, 23}; }
} // namespace colors

void applyTheme(QApplication& app) {
    initResources();
    app.setStyle(QStyleFactory::create("Fusion"));
    QPalette p;
    const QColor text = colors::text(), disabled = colors::faint();
    p.setColor(QPalette::Window, QColor(30, 34, 42));
    p.setColor(QPalette::WindowText, text);
    p.setColor(QPalette::Base, colors::field());
    p.setColor(QPalette::AlternateBase, QColor(27, 31, 38));
    p.setColor(QPalette::ToolTipBase, QColor(38, 43, 53));
    p.setColor(QPalette::ToolTipText, text);
    p.setColor(QPalette::Text, text);
    p.setColor(QPalette::Button, QColor(46, 52, 64));
    p.setColor(QPalette::ButtonText, text);
    p.setColor(QPalette::BrightText, Qt::white);
    p.setColor(QPalette::Highlight, colors::accent());
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Link, colors::accent().lighter(125));
    p.setColor(QPalette::PlaceholderText, disabled);
    p.setColor(QPalette::Mid, QColor(52, 58, 71));
    p.setColor(QPalette::Dark, colors::canvas());
    p.setColor(QPalette::Shadow, QColor(8, 9, 12));
    p.setColor(QPalette::Disabled, QPalette::Text, disabled);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, disabled);
    p.setColor(QPalette::Disabled, QPalette::WindowText, disabled);
    app.setPalette(p);
    app.setStyleSheet(QString::fromUtf8(kStyle));
}

} // namespace flowspout::app
