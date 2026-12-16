#pragma once
#include <QWidget>
#include <functional>
#include "PdfViewer/ui/PdfAnnotation.h"

class Ui_MainLeftBlock;
class PdfPanel;

class MainLeftBlock : public QWidget {
    Q_OBJECT
public:
    explicit MainLeftBlock(QWidget *parent = nullptr);
    ~MainLeftBlock() override;

    bool openPdf(const QString &path);
    void setPdfTextProvider(std::function<QString(PdfTool)> provider);

private:
    void connectSignals();

    Ui_MainLeftBlock *ui;
    PdfPanel *m_pdfPanel = nullptr;
};
