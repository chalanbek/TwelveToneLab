#pragma once
#include <QColor>
#include <QWidget>
#include <vector>
#include "PdfAnnotation.h"

class QAbstractButton;
class QButtonGroup;
class QLabel;

class PdfToolBar : public QWidget {
    Q_OBJECT
public:
    explicit PdfToolBar(QWidget *parent = nullptr);

    PdfTool tool() const;
    void setStyle(const PdfStyle &style);

    void reset();
    bool handleKey(int key);
    void setShortcutsVisible(bool visible);

signals:
    void toolChanged();
    void styleRequested(const PdfStyle &style);

private:
    void requestColor(const QColor &color);
    void pickColor();
    void changeSize(int step);
    void updateSizeLabel();

    QAbstractButton *m_panButton = nullptr;
    QButtonGroup *m_tools = nullptr;
    std::vector<QWidget *> m_swatches;
    QLabel *m_sizeLabel = nullptr;
    PdfTool m_tool = PdfTool::Pan;
    PdfStyle m_style;
};
