#include "PdfPageView.h"

#include <QBuffer>
#include <QByteArray>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileInfo>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPdfDocument>
#include <QScrollBar>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

namespace {
constexpr qreal kPageMargin     = 12.0;
constexpr qreal kPageSpacing    = 12.0;
constexpr qreal kMinZoom        = 0.25;
constexpr qreal kMaxZoom        = 5.0;
constexpr qreal kZoomStep       = 1.2;
constexpr qreal kMaxImageSide   = 4000.0;
constexpr int   kScrollStep     = 30;
constexpr qreal kMinRectSide    = 4.0;
constexpr qreal kPreviewOpacity = 0.5;

constexpr const char *kScrollBarStyle = R"QSS(
QScrollBar:vertical { background: #14161b; width: 10px; margin: 0; }
QScrollBar:horizontal { background: #14161b; height: 10px; margin: 0; }
QScrollBar::handle { background: #2a2e38; border-radius: 5px; }
QScrollBar::handle:hover { background: #353b47; }
QScrollBar::handle:vertical { min-height: 30px; }
QScrollBar::handle:horizontal { min-width: 30px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
)QSS";
}

PdfPageView::PdfPageView(QWidget *parent)
    : QAbstractScrollArea(parent)
{
    setFrameShape(QFrame::NoFrame);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    verticalScrollBar()->setStyleSheet(QString::fromLatin1(kScrollBarStyle));
    horizontalScrollBar()->setStyleSheet(QString::fromLatin1(kScrollBarStyle));
    verticalScrollBar()->setSingleStep(kScrollStep);
    horizontalScrollBar()->setSingleStep(kScrollStep);
    viewport()->setMouseTracking(true);
    setAcceptDrops(true);
}

namespace {
QByteArray toByteArray(const PCBytes &pdfBytes){
    return QByteArray(reinterpret_cast<const char *>(pdfBytes.data()), static_cast<qsizetype>(pdfBytes.size()));
}
}

bool PdfPageView::canOpen(const PCBytes &pdfBytes){
    QBuffer buffer;
    buffer.setData(toByteArray(pdfBytes));
    if(!buffer.open(QIODevice::ReadOnly)) return false;
    QPdfDocument document;
    document.load(&buffer);
    return document.status() == QPdfDocument::Status::Ready && document.pageCount() > 0;
}

void PdfPageView::setAnnotations(std::vector<PdfAnnotation> annotations){
    m_annotations = std::move(annotations);
    viewport()->update();
}

bool PdfPageView::load(const PCBytes &pdfBytes){
    auto *buffer = new QBuffer(this);
    buffer->setData(toByteArray(pdfBytes));
    if(!buffer->open(QIODevice::ReadOnly)){
        delete buffer;
        return false;
    }
    auto *document = new QPdfDocument(this);
    document->load(buffer);
    if(document->status() != QPdfDocument::Status::Ready || document->pageCount() <= 0){
        delete document;
        delete buffer;
        return false;
    }

    delete m_document;
    delete m_buffer;
    m_document = document;
    m_buffer = buffer;
    m_cache.clear();
    m_annotations.clear();
    m_draft.reset();
    m_dragButton = Qt::NoButton;
    m_zoom = 1.0;
    updateLayout();
    horizontalScrollBar()->setValue(0);
    verticalScrollBar()->setValue(0);
    updateCursor();
    viewport()->update();
    emit viewChanged();
    return true;
}

void PdfPageView::unload(){
    if(!m_document) return;
    delete m_document;
    delete m_buffer;
    m_document = nullptr;
    m_buffer = nullptr;
    m_cache.clear();
    m_annotations.clear();
    m_draft.reset();
    m_zoom = 1.0;
    m_dragButton = Qt::NoButton;
    updateLayout();
    horizontalScrollBar()->setRange(0, 0);
    verticalScrollBar()->setRange(0, 0);
    viewport()->unsetCursor();
    viewport()->update();
    emit viewChanged();
}

bool PdfPageView::hasDocument() const{
    return m_document != nullptr;
}

int PdfPageView::pageCount() const{
    return m_document ? m_document->pageCount() : 0;
}

int PdfPageView::currentPage() const{
    if(m_pages.empty()) return -1;
    return anchorAt(QRectF(viewport()->rect()).center()).page;
}

qreal PdfPageView::zoom() const{
    return m_zoom;
}

void PdfPageView::zoomIn(){
    setZoom(m_zoom * kZoomStep, QRectF(viewport()->rect()).center());
}

void PdfPageView::zoomOut(){
    setZoom(m_zoom / kZoomStep, QRectF(viewport()->rect()).center());
}

void PdfPageView::resetZoom(){
    setZoom(1.0, QRectF(viewport()->rect()).center());
}

QSizeF PdfPageView::pageSize(int page) const{
#if QT_VERSION >= QT_VERSION_CHECK(6, 4, 0)
    return m_document->pagePointSize(page);
#else
    return m_document->pageSize(page);
#endif
}

QRectF PdfPageView::pageRect(int page) const{
    return m_pages[static_cast<size_t>(page)]
        .translated(-horizontalScrollBar()->value(), -verticalScrollBar()->value());
}

PdfPageView::Anchor PdfPageView::anchorAt(const QPointF &point) const{
    Anchor anchor;
    if(m_pages.empty()) return anchor;

    const int count = static_cast<int>(m_pages.size());
    while(anchor.page < count - 1 && pageRect(anchor.page).bottom() + kPageSpacing / 2 < point.y())
        ++anchor.page;

    const QRectF rect = pageRect(anchor.page);
    anchor.relative = QPointF((point.x() - rect.left()) / rect.width(),
                              (point.y() - rect.top()) / rect.height());
    return anchor;
}

void PdfPageView::scrollToAnchor(const Anchor &anchor, const QPointF &point){
    if(m_pages.empty()) return;
    const QRectF &rect = m_pages[static_cast<size_t>(anchor.page)];
    horizontalScrollBar()->setValue(qRound(rect.left() + anchor.relative.x() * rect.width() - point.x()));
    verticalScrollBar()->setValue(qRound(rect.top() + anchor.relative.y() * rect.height() - point.y()));
}

void PdfPageView::setZoom(qreal zoom, const QPointF &point){
    const qreal clamped = std::clamp(zoom, kMinZoom, kMaxZoom);
    if(!m_document || qFuzzyCompare(clamped, m_zoom)) return;

    const Anchor anchor = anchorAt(point);
    m_zoom = clamped;
    updateLayout();
    scrollToAnchor(anchor, point);
    viewport()->update();
    emit viewChanged();
}

void PdfPageView::updateLayout(){
    m_pages.clear();
    m_contentSize = QSizeF();
    if(!m_document) return;

    const int count = m_document->pageCount();
    qreal widest = 1.0;
    for(int i = 0; i < count; ++i) widest = std::max(widest, pageSize(i).width());

    const qreal viewWidth = viewport()->width();
    const qreal scale = std::max<qreal>(1.0, viewWidth - 2 * kPageMargin) / widest * m_zoom;
    const qreal contentWidth = std::max(viewWidth, widest * scale + 2 * kPageMargin);

    qreal y = kPageMargin;
    for(int i = 0; i < count; ++i){
        const QSizeF size = pageSize(i) * scale;
        m_pages.emplace_back(QPointF((contentWidth - size.width()) / 2, y), size);
        y += size.height() + kPageSpacing;
    }
    m_contentSize = QSizeF(contentWidth, y - kPageSpacing + kPageMargin);

    horizontalScrollBar()->setPageStep(viewport()->width());
    horizontalScrollBar()->setRange(0, std::max(0, static_cast<int>(std::ceil(contentWidth - viewWidth))));
    verticalScrollBar()->setPageStep(viewport()->height());
    verticalScrollBar()->setRange(0, std::max(0, static_cast<int>(std::ceil(m_contentSize.height() - viewport()->height()))));
}

QImage PdfPageView::pageImage(int page, const QSize &size){
    QImage &image = m_cache[page];
    if(image.size() != size) image = m_document->render(page, size);
    return image;
}

void PdfPageView::paintEvent(QPaintEvent *){
    QPainter p(viewport());
    p.fillRect(viewport()->rect(), QColor(QStringLiteral("#14161b")));

    if(!m_document){
        p.setPen(QColor(QStringLiteral("#8b93a1")));
        p.drawText(viewport()->rect().adjusted(16, 16, -16, -16), Qt::AlignCenter | Qt::TextWordWrap,
                   tr("Перетащите PDF сюда\nили Файл → Импорт → PDF…"));
        if(m_dropHighlighted){
            p.setRenderHint(QPainter::Antialiasing);
            p.setPen(QPen(QColor(QStringLiteral("#6c8cff")), 2, Qt::DashLine));
            p.drawRoundedRect(QRectF(viewport()->rect()).adjusted(4, 4, -4, -4), 12, 12);
        }
        return;
    }

    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const qreal deviceScale = std::abs(p.deviceTransform().m11());
    const QRectF visible(viewport()->rect());
    const std::optional<PdfAnnotation> preview =
        m_hover && m_dragButton == Qt::NoButton ? textAt(*m_hover) : std::nullopt;

    for(int i = 0; i < static_cast<int>(m_pages.size()); ++i){
        const QRectF rect = pageRect(i);
        if(!rect.intersects(visible)){
            m_cache.remove(i);
            continue;
        }
        const qreal limit = kMaxImageSide / std::max(rect.width(), rect.height());
        const QSize size = (rect.size() * std::min(deviceScale, limit)).toSize();
        p.fillRect(rect, Qt::white);
        p.drawImage(rect, pageImage(i, size));

        p.save();
        p.setRenderHint(QPainter::Antialiasing);
        p.setClipRect(rect, Qt::IntersectClip);
        p.translate(rect.topLeft());
        p.scale(pageScale(i), pageScale(i));
        for(const PdfAnnotation &annotation : m_annotations)
            if(annotation.page == i) annotation.paint(p);
        if(m_draft && m_draft->page == i) m_draft->paint(p);
        if(preview && preview->page == i){
            p.setOpacity(kPreviewOpacity);
            preview->paint(p);
        }
        p.restore();
    }
}

void PdfPageView::resizeEvent(QResizeEvent *event){
    QAbstractScrollArea::resizeEvent(event);
    const Anchor anchor = anchorAt(QPointF(0, 0));
    updateLayout();
    scrollToAnchor(anchor, QPointF(0, 0));
    emit viewChanged();
}

void PdfPageView::scrollContentsBy(int, int){
    viewport()->update();
    emit viewChanged();
}

void PdfPageView::wheelEvent(QWheelEvent *event){
    if(!(event->modifiers() & Qt::ControlModifier)){
        QAbstractScrollArea::wheelEvent(event);
        return;
    }
    const int delta = event->angleDelta().y();
    if(delta != 0)
        setZoom(m_zoom * std::pow(kZoomStep, delta / 120.0), event->position());
    event->accept();
}

void PdfPageView::mousePressEvent(QMouseEvent *event){
    const bool pans = event->button() == Qt::LeftButton || event->button() == Qt::MiddleButton;
    if(!m_document || !pans || m_dragButton != Qt::NoButton || m_draft){
        QAbstractScrollArea::mousePressEvent(event);
        return;
    }
    if(event->button() == Qt::LeftButton && m_tool != PdfTool::Pan){
        const int page = pageAt(event->position());
        if(page >= 0){
            const QPointF position = toPage(page, event->position());
            if(m_tool == PdfTool::Rectangle){
                m_draftOrigin = position;
                m_draft = PdfAnnotation{PdfAnnotation::Type::Rectangle, page, QRectF(position, QSizeF()),
                                        QString(), m_color, m_lineWidth};
            }
            else placeText(event->position());
        }
        event->accept();
        return;
    }
    m_dragButton = event->button();
    m_dragPosition = event->position();
    viewport()->setCursor(Qt::ClosedHandCursor);
    event->accept();
}

void PdfPageView::mouseMoveEvent(QMouseEvent *event){
    m_hover = event->position();
    if(m_tool != PdfTool::Pan && m_tool != PdfTool::Rectangle) viewport()->update();
    if(m_draft){
        m_draft->rect = QRectF(m_draftOrigin, toPage(m_draft->page, event->position())).normalized();
        viewport()->update();
        event->accept();
        return;
    }
    if(m_dragButton == Qt::NoButton){
        QAbstractScrollArea::mouseMoveEvent(event);
        return;
    }
    const QPoint delta = (event->position() - m_dragPosition).toPoint();
    m_dragPosition += delta;
    horizontalScrollBar()->setValue(horizontalScrollBar()->value() - delta.x());
    verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());
    event->accept();
}

void PdfPageView::mouseReleaseEvent(QMouseEvent *event){
    if(m_draft && event->button() == Qt::LeftButton){
        if(m_draft->rect.width() >= kMinRectSide && m_draft->rect.height() >= kMinRectSide)
            emit annotationCreated(*m_draft);
        m_draft.reset();
        viewport()->update();
        event->accept();
        return;
    }
    if(event->button() != m_dragButton){
        QAbstractScrollArea::mouseReleaseEvent(event);
        return;
    }
    m_dragButton = Qt::NoButton;
    updateCursor();
    event->accept();
}

void PdfPageView::setTextProvider(TextProvider provider){
    m_textProvider = std::move(provider);
}

void PdfPageView::setTool(PdfTool tool){
    m_tool = tool;
    updateCursor();
}

void PdfPageView::setColor(const QColor &color){
    m_color = color;
}

void PdfPageView::setLineWidth(int width){
    m_lineWidth = width;
}

void PdfPageView::setFontSize(int size){
    m_fontSize = size;
}

qreal PdfPageView::pageScale(int page) const{
    return m_pages[static_cast<size_t>(page)].width() / pageSize(page).width();
}

int PdfPageView::pageAt(const QPointF &point) const{
    for(int i = 0; i < static_cast<int>(m_pages.size()); ++i)
        if(pageRect(i).contains(point)) return i;
    return -1;
}

QPointF PdfPageView::toPage(int page, const QPointF &point) const{
    const QPointF local = (point - pageRect(page).topLeft()) / pageScale(page);
    const QSizeF size = pageSize(page);
    return QPointF(std::clamp(local.x(), 0.0, size.width()),
                   std::clamp(local.y(), 0.0, size.height()));
}

std::optional<PdfAnnotation> PdfPageView::textAt(const QPointF &point) const{
    if(!m_document || !m_textProvider || m_tool == PdfTool::Pan || m_tool == PdfTool::Rectangle)
        return std::nullopt;

    const int page = pageAt(point);
    if(page < 0) return std::nullopt;

    const QString text = m_textProvider(m_tool);
    if(text.isEmpty()) return std::nullopt;

    QRectF rect = PdfAnnotation::textRect(toPage(page, point), text, m_fontSize);
    const QSizeF size = pageSize(page);
    rect.moveLeft(std::max(0.0, std::min(rect.left(), size.width() - rect.width())));
    rect.moveTop(std::max(0.0, std::min(rect.top(), size.height() - rect.height())));
    return PdfAnnotation{PdfAnnotation::Type::Text, page, rect, text, m_color, m_fontSize};
}

void PdfPageView::placeText(const QPointF &point){
    const std::optional<PdfAnnotation> annotation = textAt(point);
    if(!annotation){
        emit placementFailed();
        return;
    }
    emit annotationCreated(*annotation);
}

bool PdfPageView::viewportEvent(QEvent *event){
    if(event->type() == QEvent::Leave){
        m_hover.reset();
        viewport()->update();
    }
    return QAbstractScrollArea::viewportEvent(event);
}

void PdfPageView::updateCursor(){
    if(!m_document) viewport()->unsetCursor();
    else viewport()->setCursor(m_tool == PdfTool::Pan ? Qt::OpenHandCursor : Qt::CrossCursor);
}

QString PdfPageView::droppedPath(const QDropEvent *event) const{
    if(m_document || !event->mimeData()->hasUrls()) return QString();
    const QList<QUrl> urls = event->mimeData()->urls();
    if(urls.size() != 1 || !urls.first().isLocalFile()) return QString();
    const QString path = urls.first().toLocalFile();
    if(QFileInfo(path).suffix().compare(QStringLiteral("pdf"), Qt::CaseInsensitive) != 0) return QString();
    return path;
}

void PdfPageView::setDropHighlighted(bool highlighted){
    m_dropHighlighted = highlighted;
    viewport()->update();
}

void PdfPageView::dragEnterEvent(QDragEnterEvent *event){
    if(droppedPath(event).isEmpty()){
        event->ignore();
        return;
    }
    setDropHighlighted(true);
    event->acceptProposedAction();
}

void PdfPageView::dragMoveEvent(QDragMoveEvent *event){
    if(droppedPath(event).isEmpty()) event->ignore();
    else event->acceptProposedAction();
}

void PdfPageView::dragLeaveEvent(QDragLeaveEvent *event){
    setDropHighlighted(false);
    event->accept();
}

void PdfPageView::dropEvent(QDropEvent *event){
    const QString path = droppedPath(event);
    setDropHighlighted(false);
    if(path.isEmpty()){
        event->ignore();
        return;
    }
    event->acceptProposedAction();
    emit fileDropped(path);
}
