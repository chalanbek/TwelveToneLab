#pragma once
#include <QAbstractScrollArea>
#include <QImage>
#include <QMap>
#include <QRectF>
#include <functional>
#include <optional>
#include <vector>
#include "PdfAnnotation.h"

class QBuffer;
class QPdfDocument;

class PdfPageView : public QAbstractScrollArea {
    Q_OBJECT
public:
    explicit PdfPageView(QWidget *parent = nullptr);

    static bool canOpen(const PCBytes &pdfBytes);
    bool load(const PCBytes &pdfBytes);
    void setAnnotations(std::vector<PdfAnnotation> annotations);
    void unload();
    bool hasDocument() const;
    int pageCount() const;
    int currentPage() const;
    qreal zoom() const;

    void zoomIn();
    void zoomOut();
    void resetZoom();

    using TextProvider = std::function<QString(PdfTool)>;

    void setTextProvider(TextProvider provider);
    void setTool(PdfTool tool);
    void setColor(const QColor &color);
    void setLineWidth(int width);
    void setFontSize(int size);

signals:
    void viewChanged();
    void placementFailed();
    void annotationCreated(const PdfAnnotation &annotation);
    void fileDropped(const QString &path);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    bool viewportEvent(QEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void scrollContentsBy(int dx, int dy) override;
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    struct Anchor {
        int page = 0;
        QPointF relative;
    };

    QSizeF pageSize(int page) const;
    QRectF pageRect(int page) const;
    Anchor anchorAt(const QPointF &point) const;
    void scrollToAnchor(const Anchor &anchor, const QPointF &point);
    void setZoom(qreal zoom, const QPointF &point);
    void updateLayout();
    QImage pageImage(int page, const QSize &size);
    qreal pageScale(int page) const;
    int pageAt(const QPointF &point) const;
    QPointF toPage(int page, const QPointF &point) const;
    std::optional<PdfAnnotation> textAt(const QPointF &point) const;
    void placeText(const QPointF &point);
    void updateCursor();
    QString droppedPath(const QDropEvent *event) const;
    void setDropHighlighted(bool highlighted);

    QPdfDocument *m_document = nullptr;
    QBuffer *m_buffer = nullptr;
    std::vector<QRectF> m_pages;
    QMap<int, QImage> m_cache;
    QSizeF m_contentSize;
    qreal m_zoom = 1.0;
    bool m_dropHighlighted = false;
    QPointF m_dragPosition;
    Qt::MouseButton m_dragButton = Qt::NoButton;

    std::vector<PdfAnnotation> m_annotations;
    std::optional<PdfAnnotation> m_draft;
    QPointF m_draftOrigin;
    TextProvider m_textProvider;
    PdfTool m_tool = PdfTool::Pan;
    QColor m_color {Qt::black};
    std::optional<QPointF> m_hover;
    int m_lineWidth = 2;
    int m_fontSize = 14;
};
