#include "PCClockWidget.h"

#include <QPainter>
#include <QPen>
#include <QtMath>
#include <vector>

namespace {
constexpr qreal kRadiusRatio = 0.40;
constexpr qreal kNodeRatio   = 0.16;
constexpr qreal kOutlineWidth = 1.5;
constexpr qreal kLineWidth   = 2.0;
constexpr int   kMinSide     = 160;
constexpr qreal kFontRatio   = 1.1;
constexpr qreal kStartAngle  = -90.0;
constexpr qreal kStepAngle   = 30.0;
}

PCClockWidget::PCClockWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(kMinSide, kMinSide);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void PCClockWidget::setSet(const PCSet &set){
    m_set = set;
    update();
}

void PCClockWidget::paintEvent(QPaintEvent *){
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const QColor accent(QStringLiteral("#6c8cff"));
    const QColor idle(QStringLiteral("#8b93a1"));
    const QColor outline(QStringLiteral("#5b6270"));
    const QColor dark(QStringLiteral("#0f1115"));

    const QRectF area(rect());
    const QPointF center = area.center();
    const qreal radius = qMin(area.width(), area.height()) * kRadiusRatio;
    const qreal node = radius * kNodeRatio;

    auto position = [&](int k){
        const qreal angle = qDegreesToRadians(kStartAngle + kStepAngle * k);
        return QPointF(center.x() + radius * qCos(angle),
                       center.y() + radius * qSin(angle));
    };

    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(outline, kOutlineWidth));
    p.drawEllipse(center, radius, radius);

    std::vector<int> marked;
    for(int k = 0; k < 12; ++k)
        if(m_set.contains(k)) marked.push_back(k);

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
        const bool on = m_set.contains(k);

        if(on) p.setBrush(accent);
        else   p.setBrush(Qt::NoBrush);
        p.setPen(QPen(on ? accent : idle, kOutlineWidth));
        p.drawEllipse(point, node, node);

        p.setPen(on ? dark : idle);
        p.drawText(QRectF(point.x() - node, point.y() - node, node * 2, node * 2),
                   Qt::AlignCenter, QString::number(k));
    }
}
