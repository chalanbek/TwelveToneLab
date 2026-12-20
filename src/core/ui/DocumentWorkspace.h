#pragma once
#include <QWidget>
#include <memory>
#include "../../PcCalculator/PCContext.h"
#include "core/CommandHistory.h"

class Ui_DocumentWorkspace;
class MainLeftBlock;
class PCCalcWidget;
class ResultsPanel;
class ResultDescriptionEditor;
class QFrame;

class DocumentWorkspace : public QWidget {
    Q_OBJECT
public:
    explicit DocumentWorkspace(QWidget *parent = nullptr);
    ~DocumentWorkspace() override;

    MainLeftBlock *leftBlock() const;
    PCCalcWidget  *calcWidget() const;
    PCContext     *context();

    void undo();
    void redo();
    void markSaved();
    bool importPdf(const QString &path);
    bool importMidi(const QString &path);
    PCSnapshot snapshot() const;
    void restore(const PCSnapshot &snapshot);
    void clearPanelFocus();
    bool handlePdfKey(int key);
    bool handleMidiKey(int key);
    void applySettings();

    void setLeftPanelVisible(bool visible);
    void setRightPanelVisible(bool visible);
    void setResultsPanelVisible(bool visible);

signals:
    void modifiedChanged(bool modified);

protected:
    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void updatePanelProportions();
    void setFocusedPanel(QFrame *panel);
    void perform(std::unique_ptr<PCAction> action);
    void createResultsPanel();
    void rebuildViews();
    void updateModified();
    void connectPdfPanel();
    void syncPdf();
    void connectMidiPanel();
    void connectAnalysisPanel();
    void syncAnalysis();
    void syncMidi();

    Ui_DocumentWorkspace *ui;

    PCContext      m_context;
    CommandHistory m_history{m_context};
    MainLeftBlock *m_leftBlock          = nullptr;
    PCCalcWidget  *m_calcWidget         = nullptr;
    ResultsPanel  *m_resultsPanel       = nullptr;
    ResultDescriptionEditor *m_descriptionEditor = nullptr;
    QFrame *m_focusedPanel = nullptr;
};
