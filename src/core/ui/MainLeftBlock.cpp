#include "MainLeftBlock.h"
#include "ui_MainLeftBlock.h"
#include "PdfViewer/ui/PdfPanel.h"

#include <QButtonGroup>
#include <QStackedWidget>

MainLeftBlock::MainLeftBlock(QWidget *parent)
    : QWidget(parent), ui(new Ui_MainLeftBlock)
{
    ui->setupUi(this);

    m_pdfPanel = new PdfPanel(ui->page1);
    ui->page1Layout->addWidget(m_pdfPanel);

    ui->leftPanelTabsButtonGroup->setId(ui->btnPage1, 0);
    ui->leftPanelTabsButtonGroup->setId(ui->btnPage2, 1);
    ui->leftPanelTabsButtonGroup->setId(ui->btnPage3, 2);

    connectSignals();
}

MainLeftBlock::~MainLeftBlock(){
    delete ui;
}

bool MainLeftBlock::openPdf(const QString &path){
    if(!m_pdfPanel->load(path)) return false;
    ui->btnPage1->setChecked(true);
    ui->stackedWidget->setCurrentWidget(ui->page1);
    return true;
}

void MainLeftBlock::setPdfTextProvider(std::function<QString(PdfTool)> provider){
    m_pdfPanel->setTextProvider(std::move(provider));
}

void MainLeftBlock::connectSignals(){
    connect(ui->leftPanelTabsButtonGroup, &QButtonGroup::idClicked,
            ui->stackedWidget, &QStackedWidget::setCurrentIndex);
}
