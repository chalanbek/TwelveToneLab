#pragma once
#include <QWidget>
#include "../../PcCalculator/PCContext.h"

class Ui_DocumentWorkspace;
class MainLeftBlock;
class PCCalcWidget;
class ResultsPanel;
class ResultDescriptionEditor;

class DocumentWorkspace : public QWidget {
    Q_OBJECT
public:
    explicit DocumentWorkspace(QWidget *parent = nullptr);
    ~DocumentWorkspace() override;

    MainLeftBlock *leftBlock() const;
    PCCalcWidget  *calcWidget() const;
    PCContext     *context();

    void setLeftPanelVisible(bool visible);
    void setRightPanelVisible(bool visible);
    void setResultsPanelVisible(bool visible);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void updatePanelProportions();

    Ui_DocumentWorkspace *ui;

    PCContext      m_context;
    MainLeftBlock *m_leftBlock          = nullptr;
    PCCalcWidget  *m_calcWidget         = nullptr;
    ResultsPanel  *m_resultsPanel       = nullptr;
    ResultDescriptionEditor *m_descriptionEditor = nullptr;
};