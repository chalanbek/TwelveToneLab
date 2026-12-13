#pragma once
#include <QWidget>
#include "../PCSet.h"

class PCClockWidget : public QWidget {
    Q_OBJECT
public:
    explicit PCClockWidget(QWidget *parent = nullptr);
    void setSet(const PCSet &set);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    PCSet m_set;
};
