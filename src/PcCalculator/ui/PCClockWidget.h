#pragma once
#include <QWidget>
#include "../PCPitches.h"

class PCClockWidget : public QWidget {
    Q_OBJECT
public:
    explicit PCClockWidget(QWidget *parent = nullptr);
    void setPcs(const PCPitches &pcs);

signals:
    void pcClicked(int pc);
    void rotateRequested(int steps);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    QPointF center() const;
    qreal radius() const;
    qreal nodeRadius() const;
    qreal hubRadius() const;
    QPointF position(int k) const;
    int pcAt(const QPointF &point) const;
    bool onHub(const QPointF &point) const;
    qreal angleOf(const QPointF &point) const;

    PCPitches m_pcs;
    bool m_dragging = false;
    qreal m_lastAngle = 0.0;
    qreal m_residual = 0.0;
    qreal m_iconAngle = 0.0;
};