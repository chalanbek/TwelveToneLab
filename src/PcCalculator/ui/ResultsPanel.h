#pragma once
#include <QWidget>
#include "../PCSet.h"
 
class QVBoxLayout;
 
class ResultsPanel : public QWidget {
    Q_OBJECT
public:
    explicit ResultsPanel(QWidget *parent = nullptr);
 
    void addResult(const PCSet &set);
 
protected:
    void paintEvent(QPaintEvent *event) override;
 
private:
    QVBoxLayout *m_cardsLayout = nullptr;
};