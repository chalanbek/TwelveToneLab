#include "ResultsPanel.h"

#include <QFont>
#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QScrollArea>
#include <QStyle>
#include <QVBoxLayout>
#include <algorithm>

namespace {
constexpr int  kPanelMargin  = 8;
constexpr int  kCardMargin   = 14;
constexpr int  kCardBorder   = 1;
constexpr int  kCardSpacing  = 10;
constexpr int  kCardHeight   = 64;
constexpr int  kCardFontPt   = 11;
constexpr int  kPanelRadius  = 12;
constexpr int  kShadowSteps  = 8;
constexpr int  kShadowAlpha  = 110;
constexpr int  kWidthReserve = 6;
const char    *kWidestSample = "0 1 2 3 4 5 6 7 8";

QFont cardFont(const QFont &base){
    QFont f(base);
    f.setPointSize(kCardFontPt);
    return f;
}

PCString setContentString(const PCSet &set){
    PCVector pcs(set.begin(), set.end());
    return PCPitches(pcs).toString();
}
}

ResultsPanel::ResultsPanel(QWidget *parent)
    : QWidget(parent)
{
    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setStyleSheet(QStringLiteral("QScrollArea{background:transparent;}"));
    scroll->viewport()->setAutoFillBackground(false);

    auto *container = new QWidget;
    container->setObjectName(QStringLiteral("resultsContainer"));
    container->setStyleSheet(QStringLiteral("QWidget#resultsContainer{background:transparent;}"));

    m_cardsLayout = new QVBoxLayout(container);
    m_cardsLayout->setContentsMargins(0, 0, 0, 0);
    m_cardsLayout->setSpacing(kCardSpacing);
    m_cardsLayout->addStretch();

    scroll->setWidget(container);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(kPanelMargin, kPanelMargin, kPanelMargin, kPanelMargin);
    root->addWidget(scroll);

    const QFontMetrics fm(cardFont(font()));
    const int textWidth = fm.horizontalAdvance(QString::fromLatin1(kWidestSample));
    const int scrollbarWidth = style()->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, this);
    setFixedWidth(textWidth
                  + 2 * kCardMargin
                  + 2 * kCardBorder
                  + 2 * kPanelMargin
                  + scrollbarWidth
                  + kWidthReserve);
}

void ResultsPanel::addResult(const PCSet &set){
    if(set.size() == 0) return;

    auto *card = new QFrame;
    card->setObjectName(QStringLiteral("resultCard"));
    card->setFixedHeight(kCardHeight);
    card->setStyleSheet(QStringLiteral(
        "QFrame#resultCard{"
        "background-color:#1c1f26;"
        "border:1px solid #2a2e38;"
        "border-radius:12px;}"
        "QLabel{background:transparent;color:#e6e8ec;}"));

    auto *cardLayout = new QHBoxLayout(card);
    cardLayout->setContentsMargins(kCardMargin, 8, kCardMargin, 8);

    auto *label = new QLabel(QString::fromStdString(setContentString(set)), card);
    label->setFont(cardFont(font()));
    label->setWordWrap(true);
    cardLayout->addWidget(label);

    m_cardsLayout->insertWidget(m_cardsLayout->count() - 1, card);
}

void ResultsPanel::paintEvent(QPaintEvent *){
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);

    QPainterPath path;
    path.addRoundedRect(r, kPanelRadius, kPanelRadius);
    p.fillPath(path, QColor(QStringLiteral("#14161b")));

    p.save();
    p.setClipPath(path);
    p.setBrush(Qt::NoBrush);
    for(int i = 0; i < kShadowSteps; ++i){
        const qreal t = 1.0 - static_cast<qreal>(i) / kShadowSteps;
        p.setPen(QPen(QColor(0, 0, 0, static_cast<int>(kShadowAlpha * t * t)), 1));
        const qreal radius = std::max(0, kPanelRadius - i);
        QPainterPath ring;
        ring.addRoundedRect(r.adjusted(i, i, -i, -i), radius, radius);
        p.drawPath(ring);
    }
    p.restore();

    p.setPen(QPen(QColor(QStringLiteral("#2a2e38")), 1));
    p.setBrush(Qt::NoBrush);
    p.drawPath(path);
}