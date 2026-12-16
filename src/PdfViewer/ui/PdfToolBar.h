#pragma once
#include <QColor>
#include <QWidget>
#include <vector>
#include "PdfAnnotation.h"

class QAbstractButton;
class QLabel;

class PdfToolBar : public QWidget {
    Q_OBJECT
public:
    explicit PdfToolBar(QWidget *parent = nullptr);

    PdfTool tool() const;
    QColor color() const;
    int lineWidth() const;
    int fontSize() const;

    void reset();

signals:
    void settingsChanged();

private:
    void selectColor(const QColor &color);
    void pickColor();
    void changeSize(int step);
    void updateSizeLabel();

    QAbstractButton *m_panButton = nullptr;
    std::vector<QWidget *> m_swatches;
    QLabel *m_sizeLabel = nullptr;
    PdfTool m_tool = PdfTool::Pan;
    QColor m_color;
    int m_lineWidth = 2;
    int m_fontSize = 14;
};
