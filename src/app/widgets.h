/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#pragma once

// The pieces of the window: Flow's panels, the segmented buttons, the stat
// cards and the histogram.

#include "frame_stats.h"

#include <QFrame>
#include <QLabel>
#include <QWidget>

class QButtonGroup;
class QHBoxLayout;
class QVBoxLayout;
class QToolButton;

namespace flowspout::app {

// A card with a title bar, a body and a foot (as in Flow Midi).
class Pane : public QFrame {
    Q_OBJECT
public:
    explicit Pane(const QString& title, QWidget* parent = nullptr);
    void setTitle(const QString& title);
    QHBoxLayout* headButtons() const { return m_headButtons; }
    QVBoxLayout* body() const { return m_body; }
    QHBoxLayout* foot() const { return m_foot; }
    QWidget* footWidget() const { return m_footWidget; }

private:
    QLabel* m_title;
    QHBoxLayout* m_headButtons;
    QVBoxLayout* m_body;
    QHBoxLayout* m_foot;
    QWidget* m_footWidget;
};

// Buttons of which one is on: Fit | Fill | 1:1.
class Segmented : public QWidget {
    Q_OBJECT
public:
    explicit Segmented(const QStringList& labels, QWidget* parent = nullptr);
    int current() const;
    void setCurrent(int index);
    QToolButton* button(int index) const;

signals:
    void changed(int index);

private:
    QButtonGroup* m_group;
};

// A caption, a big value and a line under it.
class StatCard : public QFrame {
    Q_OBJECT
public:
    explicit StatCard(const QString& caption, QWidget* parent = nullptr);
    void setValue(const QString& value, const QString& sub = {}, const QColor& color = {});
    QString value() const { return m_value->text(); }

private:
    QLabel* m_value;
    QLabel* m_sub;
};

// R, G and B of a picture, one over the other.
class HistogramView : public QWidget {
    Q_OBJECT
public:
    explicit HistogramView(QWidget* parent = nullptr);
    void setHistogram(const Histogram& h);
    void clear();
    QSize sizeHint() const override { return {280, 80}; }

protected:
    void paintEvent(QPaintEvent*) override;

private:
    Histogram m_h;
    bool m_has = false;
};

// A button that stays on or off, in Flow's look.
QToolButton* toggleButton(const QString& text, const QString& tip, QWidget* parent = nullptr);
// A blue section title of a panel ("Virtual screens").
QLabel* sectionLabel(const QString& text);

} // namespace flowspout::app
