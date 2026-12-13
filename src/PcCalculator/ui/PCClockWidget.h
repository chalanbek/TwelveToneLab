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

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    QPointF center() const;
    qreal radius() const;
    qreal nodeRadius() const;
    QPointF position(int k) const;
    int pcAt(const QPointF &point) const;

    PCPitches m_pcs;
};