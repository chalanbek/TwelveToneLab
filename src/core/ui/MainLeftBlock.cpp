#include "MainLeftBlock.h"
#include "ui_MainLeftBlock.h"

#include <QButtonGroup>
#include <QStackedWidget>

MainLeftBlock::MainLeftBlock(QWidget *parent)
    : QWidget(parent), ui(new Ui_MainLeftBlock)
{
    ui->setupUi(this);

    ui->leftPanelTabsButtonGroup->setId(ui->btnPage1, 0);
    ui->leftPanelTabsButtonGroup->setId(ui->btnPage2, 1);
    ui->leftPanelTabsButtonGroup->setId(ui->btnPage3, 2);

    connectSignals();
}

MainLeftBlock::~MainLeftBlock(){
    delete ui;
}

void MainLeftBlock::connectSignals(){
    connect(ui->leftPanelTabsButtonGroup, &QButtonGroup::idClicked,
            ui->stackedWidget, &QStackedWidget::setCurrentIndex);
}
