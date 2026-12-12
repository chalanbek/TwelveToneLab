#include "MainWindow.h"
#include "ui_MainWindow.h"
#include "MainMenuBar.h"
#include "DocumentWorkspace.h"

#include <QStackedWidget>
#include <QTabBar>

MainWindow::MainWindow(QWidget *parent)
: QMainWindow(parent), ui(new Ui_MainWindow){
    ui->setupUi(this);

    // Код левой панели (кнопки навигации, QStackedWidget, QButtonGroup)
    // и создание PCCalcWidget перенесены в DocumentWorkspace / MainLeftBlock.

    ui->fileTabs->setExpanding(false);
    ui->fileTabs->setMovable(false);
    ui->fileTabs->setDrawBase(false);
    ui->fileTabs->setElideMode(Qt::ElideRight);
    ui->fileTabs->setUsesScrollButtons(true);
    ui->fileTabs->setDocumentMode(true);

    // Вкладка файла и страница workspaceStack связаны по индексу.
    // Это работает, пока вкладки нельзя перетаскивать (setMovable(false)):
    // при добавлении/закрытии вкладки нужно синхронно добавлять/удалять страницу стека.
    connect(ui->fileTabs, &QTabBar::currentChanged,
            ui->workspaceStack, &QStackedWidget::setCurrentIndex);

    m_menuBar = new MainMenuBar(this);
    setMenuBar(m_menuBar);

    connect(m_menuBar, &MainMenuBar::newRequested,       this, &MainWindow::newFile);
    connect(m_menuBar, &MainMenuBar::openRequested,      this, &MainWindow::openFile);
    connect(m_menuBar, &MainMenuBar::saveRequested,      this, &MainWindow::saveCurrentFile);
    connect(m_menuBar, &MainMenuBar::saveAsRequested,    this, &MainWindow::saveCurrentFileAs);
    connect(m_menuBar, &MainMenuBar::closeTabRequested,  this, [this]{
        closeFileTab(ui->fileTabs->currentIndex());
    });
    connect(m_menuBar, &MainMenuBar::exitRequested,      this, &QWidget::close);
    newFile();
}

MainWindow::~MainWindow(){
    delete ui;
}

int MainWindow::addFileTab(const QString &title, const QString &path){
    // Путь пока не используется: привязка к сохранению файла не реализована.
    Q_UNUSED(path)

    // Сначала добавляем рабочую область, затем вкладку: индексы вкладки и страницы стека совпадают,
    // а сигнал currentChanged от первой вкладки уже найдёт страницу в стеке.
    auto *workspace = new DocumentWorkspace(ui->workspaceStack);
    ui->workspaceStack->addWidget(workspace);

    const int index = ui->fileTabs->addTab(title);
    ui->fileTabs->setCurrentIndex(index);
    return index;
}

void MainWindow::closeFileTab(int index){
    Q_UNUSED(index)
    // TODO (реализация): удалить вкладку и соответствующий DocumentWorkspace из ui->workspaceStack.
}

void MainWindow::newFile(){
    // Создаёт новую вкладку с пустой рабочей областью; при запуске вызывается из конструктора.
    addFileTab(tr("Без названия %1").arg(++m_untitledCounter));
}

void MainWindow::openFile(){
    // TODO (реализация)
}

void MainWindow::saveCurrentFile(){
    // TODO (реализация)
}

void MainWindow::saveCurrentFileAs(){
    // TODO (реализация)
}
