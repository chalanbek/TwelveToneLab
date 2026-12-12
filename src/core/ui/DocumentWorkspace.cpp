#include "DocumentWorkspace.h"
#include "ui_DocumentWorkspace.h"

#include "MainLeftBlock.h"
#include "../../PcCalculator/ui/PCCalcWidget.h"

DocumentWorkspace::DocumentWorkspace(QWidget *parent)
    : QWidget(parent), ui(new Ui_DocumentWorkspace)
{
    ui->setupUi(this);

    m_leftBlock = new MainLeftBlock(ui->leftPanel);
    ui->leftLayout->addWidget(m_leftBlock);

    m_calcWidget = new PCCalcWidget(&m_context, ui->rightPanel);
    ui->rightLayout->addWidget(m_calcWidget);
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
