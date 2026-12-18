#include "MainLeftBlock.h"
#include "ui_MainLeftBlock.h"
#include "PdfViewer/ui/PdfPanel.h"
#include "MidiViewer/ui/MidiPanel.h"
#include "AnalysisViewer/ui/AnalysisPanel.h"

#include <QButtonGroup>
#include <QStackedWidget>

MainLeftBlock::MainLeftBlock(QWidget *parent)
    : QWidget(parent), ui(new Ui_MainLeftBlock)
{
    ui->setupUi(this);

    m_pdfPanel = new PdfPanel(ui->page1);
    ui->page1Layout->addWidget(m_pdfPanel);

    m_midiPanel = new MidiPanel(ui->page2);
    ui->page2Layout->addWidget(m_midiPanel);

    m_analysisPanel = new AnalysisPanel(ui->page3);
    ui->page3Layout->addWidget(m_analysisPanel);

    ui->leftPanelTabsButtonGroup->setId(ui->btnPage1, 0);
    ui->leftPanelTabsButtonGroup->setId(ui->btnPage2, 1);
    ui->leftPanelTabsButtonGroup->setId(ui->btnPage3, 2);

    connectSignals();
}

MainLeftBlock::~MainLeftBlock(){
    delete ui;
}

PdfPanel *MainLeftBlock::pdfPanel() const{
    return m_pdfPanel;
}

void MainLeftBlock::showPdfPage(){
    ui->btnPage1->setChecked(true);
    ui->stackedWidget->setCurrentWidget(ui->page1);
}

bool MainLeftBlock::isPdfPageShown() const{
    return ui->stackedWidget->currentWidget() == ui->page1;
}

MidiPanel *MainLeftBlock::midiPanel() const{
    return m_midiPanel;
}

bool MainLeftBlock::isMidiPageShown() const{
    return ui->stackedWidget->currentWidget() == ui->page2;
}

void MainLeftBlock::showMidiPage(){
    ui->btnPage2->setChecked(true);
    ui->stackedWidget->setCurrentWidget(ui->page2);
}

AnalysisPanel *MainLeftBlock::analysisPanel() const{
    return m_analysisPanel;
}

bool MainLeftBlock::isAnalysisPageShown() const{
    return ui->stackedWidget->currentWidget() == ui->page3;
}

void MainLeftBlock::showAnalysisPage(){
    ui->btnPage3->setChecked(true);
    ui->stackedWidget->setCurrentWidget(ui->page3);
}

void MainLeftBlock::connectSignals(){
    connect(ui->leftPanelTabsButtonGroup, &QButtonGroup::idClicked,
            ui->stackedWidget, &QStackedWidget::setCurrentIndex);
}
