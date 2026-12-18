#pragma once
#include <QWidget>

class Ui_MainLeftBlock;
class PdfPanel;
class MidiPanel;
class AnalysisPanel;

class MainLeftBlock : public QWidget {
    Q_OBJECT
public:
    explicit MainLeftBlock(QWidget *parent = nullptr);
    ~MainLeftBlock() override;

    PdfPanel *pdfPanel() const;
    void showPdfPage();
    bool isPdfPageShown() const;
    MidiPanel *midiPanel() const;
    bool isMidiPageShown() const;
    void showMidiPage();
    AnalysisPanel *analysisPanel() const;
    bool isAnalysisPageShown() const;
    void showAnalysisPage();

private:
    void connectSignals();

    Ui_MainLeftBlock *ui;
    PdfPanel *m_pdfPanel = nullptr;
    MidiPanel *m_midiPanel = nullptr;
    AnalysisPanel *m_analysisPanel = nullptr;
};
