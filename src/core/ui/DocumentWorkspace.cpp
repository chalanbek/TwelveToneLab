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

    m_descriptionEditor = new ResultDescriptionEditor(this);

    connect(m_calcWidget, &PCCalcWidget::recordRequested, this, [this]{
        if(const PCResult *result = m_context.addResult())
            m_resultsPanel->addResult(*result);
    });
    connect(m_resultsPanel, &ResultsPanel::deleteRequested, this, [this](int index){
        m_context.removeResult(index);
    });
    connect(m_resultsPanel, &ResultsPanel::moveRequested, this, [this](int from, int to){
        m_context.moveResult(from, to);
    });
    connect(m_resultsPanel, &ResultsPanel::editRequested, this, [this](int index){
        const auto &results = m_context.getResults();
        if(index < 0 || index >= static_cast<int>(results.size())) return;
        m_descriptionEditor->open(index, results[static_cast<size_t>(index)].getDesription());
    });
    connect(m_descriptionEditor, &ResultDescriptionEditor::saved, this,
            [this](int index, const PCString &description){
        m_context.setResultDescription(index, description);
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

void DocumentWorkspace::setLeftPanelVisible(bool visible){
    ui->leftPanel->setVisible(visible);
    updatePanelProportions();
}

void DocumentWorkspace::setRightPanelVisible(bool visible){
    ui->rightPanel->setVisible(visible);
    updatePanelProportions();
}

void DocumentWorkspace::setResultsPanelVisible(bool visible){
    m_resultsPanel->setVisible(visible);
    updatePanelProportions();
}

void DocumentWorkspace::resizeEvent(QResizeEvent *event){
    QWidget::resizeEvent(event);
    if(m_descriptionEditor) m_descriptionEditor->setGeometry(rect());
    updatePanelProportions();
}

void DocumentWorkspace::updatePanelProportions(){
    const int extra = m_resultsPanel->isHidden()
        ? 0
        : m_resultsPanel->minimumWidth() + ui->rightLayout->spacing();
    const int available = width() - ui->contentLayout->spacing();
    const int left = std::max(1, (available - extra) / 2);
    const int right = std::max(1, available - left);
    ui->contentLayout->setStretch(0, left);
    ui->contentLayout->setStretch(1, right);
}