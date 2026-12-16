#pragma once
#include <QWidget>

class Ui_MainLeftBlock;
class PdfPanel;

class MainLeftBlock : public QWidget {
    Q_OBJECT
public:
    explicit MainLeftBlock(QWidget *parent = nullptr);
    ~MainLeftBlock() override;

    bool openPdf(const QString &path);

private:
    void connectSignals();

    Ui_MainLeftBlock *ui;
    PdfPanel *m_pdfPanel = nullptr;
};
