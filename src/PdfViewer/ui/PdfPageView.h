#pragma once
#include <QAbstractScrollArea>
#include <QImage>
#include <QMap>
#include <QRectF>
#include <vector>

class QPdfDocument;

class PdfPageView : public QAbstractScrollArea {
    Q_OBJECT
public:
    explicit PdfPageView(QWidget *parent = nullptr);

    bool load(const QString &path);
    void unload();
    bool hasDocument() const;
    int pageCount() const;
    int currentPage() const;
    qreal zoom() const;

    void zoomIn();
    void zoomOut();
    void resetZoom();

signals:
    void viewChanged();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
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

    QPdfDocument *m_document = nullptr;
    std::vector<QRectF> m_pages;
    QMap<int, QImage> m_cache;
    QSizeF m_contentSize;
    qreal m_zoom = 1.0;
    QPointF m_dragPosition;
    Qt::MouseButton m_dragButton = Qt::NoButton;
};
