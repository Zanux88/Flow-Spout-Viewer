/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

#include "widgets.h"

#include "theme.h"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QPainter>
#include <QPainterPath>
#include <QToolButton>
#include <QVBoxLayout>

#include <cmath>

namespace flowspout::app {

// --- Pane ---------------------------------------------------------------------

Pane::Pane(const QString& title, QWidget* parent) : QFrame(parent) {
    setObjectName("pane");
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);
    auto* head = new QWidget;
    head->setObjectName("paneHead");
    auto* hl = new QHBoxLayout(head);
    hl->setContentsMargins(12, 7, 8, 7);
    m_title = new QLabel(title);
    m_title->setObjectName("paneTitle");
    hl->addWidget(m_title);
    hl->addStretch();
    m_headButtons = new QHBoxLayout;
    m_headButtons->setSpacing(6);
    hl->addLayout(m_headButtons);
    outer->addWidget(head);
    auto* bodyWidget = new QWidget;
    m_body = new QVBoxLayout(bodyWidget);
    m_body->setContentsMargins(0, 0, 0, 0);
    m_body->setSpacing(0);
    outer->addWidget(bodyWidget, 1);
    m_footWidget = new QWidget;
    m_footWidget->setObjectName("paneFoot");
    m_foot = new QHBoxLayout(m_footWidget);
    m_foot->setContentsMargins(12, 7, 8, 7);
    outer->addWidget(m_footWidget);
}

void Pane::setTitle(const QString& title) { m_title->setText(title); }

// --- Segmented ------------------------------------------------------------------

Segmented::Segmented(const QStringList& labels, QWidget* parent) : QWidget(parent) {
    setObjectName("segment");
    setAttribute(Qt::WA_StyledBackground);
    auto* l = new QHBoxLayout(this);
    l->setContentsMargins(2, 2, 2, 2);
    l->setSpacing(2);
    m_group = new QButtonGroup(this);
    m_group->setExclusive(true);
    for (int i = 0; i < labels.size(); ++i) {
        auto* b = new QToolButton;
        b->setObjectName("segButton");
        b->setText(labels[i]);
        b->setCheckable(true);
        b->setChecked(i == 0);
        m_group->addButton(b, i);
        l->addWidget(b);
    }
    connect(m_group, &QButtonGroup::idClicked, this, &Segmented::changed);
}

int Segmented::current() const { return m_group->checkedId(); }

void Segmented::setCurrent(int index) {
    if (auto* b = m_group->button(index)) b->setChecked(true);
}

QToolButton* Segmented::button(int index) const { return qobject_cast<QToolButton*>(m_group->button(index)); }

// --- StatCard -------------------------------------------------------------------

StatCard::StatCard(const QString& caption, QWidget* parent) : QFrame(parent) {
    setObjectName("statCard");
    auto* l = new QVBoxLayout(this);
    l->setContentsMargins(13, 8, 13, 9);
    l->setSpacing(1);
    auto* c = new QLabel(caption.toUpper());
    c->setObjectName("cardCaption");
    m_value = new QLabel(QStringLiteral("–"));
    m_value->setObjectName("bigValue");
    m_sub = new QLabel;
    m_sub->setObjectName("cardSub");
    l->addWidget(c);
    l->addWidget(m_value);
    l->addWidget(m_sub);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void StatCard::setValue(const QString& value, const QString& sub, const QColor& color) {
    m_value->setText(value);
    m_sub->setText(sub);
    m_value->setStyleSheet(color.isValid() ? QStringLiteral("color: %1;").arg(color.name()) : QString());
}

// --- HistogramView ----------------------------------------------------------------

HistogramView::HistogramView(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(70);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void HistogramView::setHistogram(const Histogram& h) {
    m_h = h;
    m_has = true;
    update();
}

void HistogramView::clear() {
    m_has = false;
    update();
}

void HistogramView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    p.setPen(QPen(QColor(35, 40, 51), 1));
    p.setBrush(QColor(15, 18, 22));
    p.drawRoundedRect(r, 6, 6);
    if (!m_has || m_h.peak == 0) return;
    // A square root scale: the dark parts of a picture stay visible.
    const double top = std::sqrt(double(m_h.peak));
    auto draw = [&](const std::array<std::uint32_t, 256>& bins, QColor c) {
        QPainterPath path;
        const QRectF in = r.adjusted(3, 4, -3, -2);
        path.moveTo(in.bottomLeft());
        for (int i = 0; i < 256; ++i) {
            const double x = in.left() + in.width() * i / 255.0;
            const double y = in.bottom() - in.height() * std::sqrt(double(bins[std::size_t(i)])) / top;
            path.lineTo(x, y);
        }
        path.lineTo(in.bottomRight());
        path.closeSubpath();
        c.setAlpha(110);
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawPath(path);
    };
    p.setCompositionMode(QPainter::CompositionMode_Plus);
    draw(m_h.r, QColor(239, 68, 68));
    draw(m_h.g, QColor(34, 197, 94));
    draw(m_h.b, QColor(59, 130, 246));
}

// --- helpers ----------------------------------------------------------------------

QToolButton* toggleButton(const QString& text, const QString& tip, QWidget* parent) {
    auto* b = new QToolButton(parent);
    b->setObjectName("toggleButton");
    b->setText(text);
    b->setToolTip(tip);
    b->setCheckable(true);
    return b;
}

QLabel* sectionLabel(const QString& text) {
    auto* l = new QLabel(text);
    l->setObjectName("section");
    return l;
}

} // namespace flowspout::app
