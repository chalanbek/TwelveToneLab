#include "PCClockWidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QtMath>
#include <cmath>
#include <vector>

namespace {
constexpr qreal kRadiusRatio     = 0.40;
constexpr qreal kNodeRatio       = 0.16;
constexpr qreal kHitRatio        = 1.3;
constexpr qreal kHubRatio        = 0.22;
constexpr qreal kArrowRatio      = 0.70;
constexpr qreal kArrowHead       = 40.0;
constexpr qreal kArrowSpan       = 130.0;
constexpr qreal kArrowHeadAngle  = 35.0;
constexpr qreal kArrowHeadRatio  = 0.50;
constexpr qreal kOutlineWidth    = 1.5;
constexpr qreal kLineWidth       = 2.0;
constexpr int   kMinSide         = 160;
constexpr qreal kFontRatio       = 1.1;
constexpr qreal kStartAngle      = -90.0;
constexpr qreal kStepAngle       = 30.0;
}

PCClockWidget::PCClockWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(kMinSide, kMinSide);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMouseTracking(true);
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

qreal PCClockWidget::hubRadius() const{
    return radius() * kHubRatio;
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

bool PCClockWidget::onHub(const QPointF &point) const{
    const QPointF d = point - center();
    const qreal hub = hubRadius();
    return d.x() * d.x() + d.y() * d.y() <= hub * hub;
}

qreal PCClockWidget::angleOf(const QPointF &point) const{
    const QPointF d = point - center();
    return qRadiansToDegrees(qAtan2(d.y(), d.x()));
}

void PCClockWidget::paintEvent(QPaintEvent *){
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const QColor accent(QStringLiteral("#6c8cff"));
    const QColor idle(QStringLiteral("#8b93a1"));
    const QColor outline(QStringLiteral("#5b6270"));
    const QColor dark(QStringLiteral("#0f1115"));
    const QColor hubFill(QStringLiteral("#1c1f26"));

    const QPointF c = center();
    const qreal r = radius();
    const qreal node = nodeRadius();
    const qreal hub = hubRadius();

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

    const QColor hubColor = m_dragging ? accent : (m_pcs.size() > 0 ? idle : outline);
    p.setBrush(hubFill);
    p.setPen(QPen(hubColor, kOutlineWidth));
    p.drawEllipse(c, hub, hub);

    const qreal arrowR = hub * kArrowRatio;
    const QRectF arrowRect(c.x() - arrowR, c.y() - arrowR, arrowR * 2, arrowR * 2);
    const qreal wing = qDegreesToRadians(kArrowHeadAngle);
    const qreal headLen = arrowR * kArrowHeadRatio;

    auto pointOn = [&](qreal rad){
        return QPointF(c.x() + arrowR * qCos(rad), c.y() - arrowR * qSin(rad));
    };
    auto rotated = [](const QPointF &v, qreal a){
        return QPointF(v.x() * qCos(a) - v.y() * qSin(a),
                       v.x() * qSin(a) + v.y() * qCos(a));
    };
    auto drawHead = [&](const QPointF &tip, const QPointF &forward){
        const QPointF back = -forward;
        p.drawLine(tip, tip + headLen * rotated(back, wing));
        p.drawLine(tip, tip + headLen * rotated(back, -wing));
    };

    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(hubColor, kLineWidth, Qt::SolidLine, Qt::RoundCap));

    for(const qreal base : {kArrowHead, kArrowHead + 180.0}){
        const qreal headDeg = base - m_iconAngle;
        const qreal headRad = qDegreesToRadians(headDeg);
        p.drawArc(arrowRect, qRound(headDeg * 16), qRound(kArrowSpan * 16));
        drawHead(pointOn(headRad), QPointF(qSin(headRad), qCos(headRad)));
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
    const QPointF point = event->position();
    if(onHub(point)){
        if(m_pcs.size() > 0){
            m_dragging = true;
            m_lastAngle = angleOf(point);
            m_residual = 0.0;
            setCursor(Qt::ClosedHandCursor);
            update();
        }
        event->accept();
        return;
    }
    const int pc = pcAt(point);
    if(pc >= 0) emit pcClicked(pc);
    event->accept();
}

void PCClockWidget::mouseMoveEvent(QMouseEvent *event){
    const QPointF point = event->position();

    if(!m_dragging){
        Qt::CursorShape shape = Qt::ArrowCursor;
        if(onHub(point)) shape = m_pcs.size() > 0 ? Qt::OpenHandCursor : Qt::ArrowCursor;
        else if(pcAt(point) >= 0) shape = Qt::PointingHandCursor;
        setCursor(shape);
        return;
    }

    const qreal current = angleOf(point);
    qreal delta = current - m_lastAngle;
    while(delta > 180.0) delta -= 360.0;
    while(delta <= -180.0) delta += 360.0;
    m_lastAngle = current;

    m_iconAngle = std::fmod(m_iconAngle + delta, 360.0);

    m_residual += delta;
    while(m_residual >= kStepAngle){
        m_residual -= kStepAngle;
        emit rotateRequested(1);
    }
    while(m_residual <= -kStepAngle){
        m_residual += kStepAngle;
        emit rotateRequested(-1);
    }
    update();
}

void PCClockWidget::mouseReleaseEvent(QMouseEvent *event){
    if(event->button() != Qt::LeftButton || !m_dragging){
        QWidget::mouseReleaseEvent(event);
        return;
    }
    m_dragging = false;
    m_residual = 0.0;
    setCursor(onHub(event->position()) ? Qt::OpenHandCursor : Qt::ArrowCursor);
    update();
    event->accept();
}