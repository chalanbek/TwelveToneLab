#include "ZoomView.h"

#include <QApplication>
#include <QEvent>
#include <QGraphicsProxyWidget>
#include <QGraphicsScene>
#include <QPainter>
#include <QTimer>
#include <QWheelEvent>
#include <algorithm>
#include <array>
#include <cmath>

namespace {
constexpr std::array<qreal, 8> kZoomFactors {0.75, 0.9, 1.0, 1.1, 1.25, 1.5, 1.75, 2.0};
constexpr int kDefaultLevel = 2;
}

ZoomView::ZoomView(QWidget *content, QWidget *parent)
    : QGraphicsView(parent), m_level(kDefaultLevel)
{
    setScene(new QGraphicsScene(this));
    setFrameShape(QFrame::NoFrame);
    setAlignment(Qt::AlignLeft | Qt::AlignTop);
    setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
    setBackgroundBrush(QColor(QStringLiteral("#14161b")));

    content->setParent(nullptr);
    content->setAcceptDrops(true);
    m_proxy = scene()->addWidget(content);
    content->installEventFilter(this);
    content->show();

    connect(m_proxy, &QGraphicsWidget::geometryChanged, this, [this]{
        scene()->setSceneRect(QRectF(QPointF(), m_proxy->size()));
    });
}

int ZoomView::levelCount(){
    return static_cast<int>(kZoomFactors.size());
}

int ZoomView::percentAt(int level){
    const int index = std::clamp(level, 0, levelCount() - 1);
    return static_cast<int>(std::lround(kZoomFactors[static_cast<size_t>(index)] * 100.0));
}

int ZoomView::level() const{
    return m_level;
}

void ZoomView::setLevel(int level){
    setZoomLevel(level);
}

void ZoomView::zoomIn(){
    setZoomLevel(m_level + 1);
}

void ZoomView::zoomOut(){
    setZoomLevel(m_level - 1);
}

void ZoomView::resetZoom(){
    setZoomLevel(kDefaultLevel);
}

void ZoomView::resizeEvent(QResizeEvent *event){
    QGraphicsView::resizeEvent(event);
    updateContentGeometry();
}

bool ZoomView::eventFilter(QObject *watched, QEvent *event){
    if(event->type() == QEvent::LayoutRequest)
        QTimer::singleShot(0, this, [this]{ updateContentGeometry(); });
    return QGraphicsView::eventFilter(watched, event);
}

void ZoomView::wheelEvent(QWheelEvent *event){
    const QPointF scenePos = mapToScene(event->position().toPoint());
    if(scene()->itemAt(scenePos, transform()) != m_proxy){
        QGraphicsView::wheelEvent(event);
        return;
    }

    QWidget *content = m_proxy->widget();
    const QPointF contentPos = m_proxy->mapFromScene(scenePos);
    QWidget *target = content->childAt(contentPos.toPoint());
    if(!target) target = content;

    QWheelEvent forwarded(target->mapFrom(content, contentPos), event->globalPosition(),
                          event->pixelDelta(), event->angleDelta(), event->buttons(),
                          event->modifiers(), event->phase(), event->inverted(), event->source());
    QApplication::sendEvent(target, &forwarded);
    event->setAccepted(forwarded.isAccepted());
}

void ZoomView::setZoomLevel(int level){
    m_level = std::clamp(level, 0, static_cast<int>(kZoomFactors.size()) - 1);
    updateContentGeometry();
}

void ZoomView::updateContentGeometry(){
    const qreal factor = kZoomFactors[static_cast<size_t>(m_level)];
    setTransform(QTransform::fromScale(factor, factor));

    const QSize available = maximumViewportSize();
    m_proxy->resize(std::floor(available.width() / factor),
                    std::floor(available.height() / factor));
    scene()->setSceneRect(QRectF(QPointF(), m_proxy->size()));
}
