#pragma once
#include <QWidget>

class Ui_MainLeftBlock;
class PdfPanel;

class MainLeftBlock : public QWidget {
    Q_OBJECT
public:
    explicit MainLeftBlock(QWidget *parent = nullptr);
    ~MainLeftBlock() override;

    PdfPanel *pdfPanel() const;
    void showPdfPage();
    bool isPdfPageShown() const;

private:
    void connectSignals();

    Ui_MainLeftBlock *ui;
    PdfPanel *m_pdfPanel = nullptr;
};
