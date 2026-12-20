#pragma once
#include <QGraphicsView>

class QGraphicsProxyWidget;

class ZoomView : public QGraphicsView {
public:
    explicit ZoomView(QWidget *content, QWidget *parent = nullptr);

    static int levelCount();
    static int percentAt(int level);

    int level() const;
    void setLevel(int level);

    void zoomIn();
    void zoomOut();
    void resetZoom();

protected:
    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    void setZoomLevel(int level);
    void updateContentGeometry();

    QGraphicsProxyWidget *m_proxy = nullptr;
    int m_level;
};
