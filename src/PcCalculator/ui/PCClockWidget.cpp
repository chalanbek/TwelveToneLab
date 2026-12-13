#include "PCClockWidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QtMath>
#include <vector>

namespace {
constexpr qreal kRadiusRatio  = 0.40;
constexpr qreal kNodeRatio    = 0.16;
constexpr qreal kHitRatio     = 1.3;
constexpr qreal kOutlineWidth = 1.5;
constexpr qreal kLineWidth    = 2.0;
constexpr int   kMinSide      = 160;
constexpr qreal kFontRatio    = 1.1;
constexpr qreal kStartAngle   = -90.0;
constexpr qreal kStepAngle    = 30.0;
}

PCClockWidget::PCClockWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(kMinSide, kMinSide);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setCursor(Qt::PointingHandCursor);
}

void PCClockWidget::setPcs(const PCPitches &pcs){
    m_pcs = pcs;
    update();
}

QPointF PCClockWidget::center() const{
    return QRectF(rect()).center();
}

qreal PCClockWidget::radius() const{
    return qMin(width(), height()) * kRadiusRatio;
}

qreal PCClockWidget::nodeRadius() const{
    return radius() * kNodeRatio;
}

QPointF PCClockWidget::position(int k) const{
    const QPointF c = center();
    const qreal r = radius();
    const qreal angle = qDegreesToRadians(kStartAngle + kStepAngle * k);
    return QPointF(c.x() + r * qCos(angle), c.y() + r * qSin(angle));
}

int PCClockWidget::pcAt(const QPointF &point) const{
    const qreal hit = nodeRadius() * kHitRatio;
    for(int k = 0; k < 12; ++k){
        const QPointF d = point - position(k);
        if(d.x() * d.x() + d.y() * d.y() <= hit * hit) return k;
    }
    return -1;
}

void PCClockWidget::paintEvent(QPaintEvent *){
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const QColor accent(QStringLiteral("#6c8cff"));
    const QColor idle(QStringLiteral("#8b93a1"));
    const QColor outline(QStringLiteral("#5b6270"));
    const QColor dark(QStringLiteral("#0f1115"));

    const QPointF c = center();
    const qreal r = radius();
    const qreal node = nodeRadius();

    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(outline, kOutlineWidth));
    p.drawEllipse(c, r, r);

    std::vector<int> marked;
    for(int k = 0; k < 12; ++k)
        if(m_pcs.contains(k)) marked.push_back(k);

    const size_t count = marked.size();
    if(count >= 2){
        const size_t segments = count == 2 ? 1 : count;
        p.setPen(QPen(accent, kLineWidth, Qt::SolidLine, Qt::RoundCap));
        for(size_t i = 0; i < segments; ++i)
            p.drawLine(position(marked[i]), position(marked[(i + 1) % count]));
    }

    QFont font = this->font();
    font.setPixelSize(qRound(node * kFontRatio));
    p.setFont(font);

    for(int k = 0; k < 12; ++k){
        const QPointF point = position(k);
        const bool on = m_pcs.contains(k);

        if(on) p.setBrush(accent);
        else   p.setBrush(Qt::NoBrush);
        p.setPen(QPen(on ? accent : idle, kOutlineWidth));
        p.drawEllipse(point, node, node);

        p.setPen(on ? dark : idle);
        p.drawText(QRectF(point.x() - node, point.y() - node, node * 2, node * 2),
                   Qt::AlignCenter, QString::number(k));
    }
}

void PCClockWidget::mousePressEvent(QMouseEvent *event){
    if(event->button() != Qt::LeftButton){
        QWidget::mousePressEvent(event);
        return;
    }
    const int pc = pcAt(event->position());
    if(pc >= 0) emit pcClicked(pc);
    event->accept();
}