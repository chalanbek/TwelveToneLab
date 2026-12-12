#include "DocumentWorkspace.h"
#include "ui_DocumentWorkspace.h"

#include "MainLeftBlock.h"
#include "../../PcCalculator/ui/PCCalcWidget.h"
#include "../../PcCalculator/ui/ResultsPanel.h"

#include <algorithm>

DocumentWorkspace::DocumentWorkspace(QWidget *parent)
    : QWidget(parent), ui(new Ui_DocumentWorkspace)
{
    ui->setupUi(this);

    m_leftBlock = new MainLeftBlock(ui->leftPanel);
    ui->leftLayout->addWidget(m_leftBlock);

    m_calcWidget = new PCCalcWidget(&m_context, ui->rightPanel);
    ui->rightLayout->addWidget(m_calcWidget, 1);

    m_resultsPanel = new ResultsPanel(ui->rightPanel);
    ui->rightLayout->addWidget(m_resultsPanel, 0);

    connect(m_calcWidget, &PCCalcWidget::recordRequested, this, [this]{
        m_resultsPanel->addResult(m_context.getSet());
    });
}

DocumentWorkspace::~DocumentWorkspace(){
    delete ui;
}

MainLeftBlock *DocumentWorkspace::leftBlock() const{
    return m_leftBlock;
}

PCCalcWidget *DocumentWorkspace::calcWidget() const{
    return m_calcWidget;
}

PCContext *DocumentWorkspace::context(){
    return &m_context;
}

void DocumentWorkspace::resizeEvent(QResizeEvent *event){
    QWidget::resizeEvent(event);
    updatePanelProportions();
}

void DocumentWorkspace::updatePanelProportions(){
    const int extra = m_resultsPanel->minimumWidth() + ui->rightLayout->spacing();
    const int available = width() - ui->contentLayout->spacing();
    const int left = std::max(1, (available - extra) / 2);
    const int right = std::max(1, available - left);
    ui->contentLayout->setStretch(0, left);
    ui->contentLayout->setStretch(1, right);
}