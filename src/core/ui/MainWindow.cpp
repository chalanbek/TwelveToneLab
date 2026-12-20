#include "MainWindow.h"
#include "ui_MainWindow.h"
#include "MainMenuBar.h"
#include "DocumentWorkspace.h"
#include "HelpOverlay.h"
#include "ZoomView.h"
#include "InputOverlay.h"
#include "ConfirmOverlay.h"
#include "SettingsOverlay.h"
#include "HomePage.h"
#include "PcCalculator/ui/PCCalcWidget.h"
#include "core/AppSettings.h"
#include "core/defines.h"
#include "core/ProjectFile.h"
#include "core/RecentFiles.h"
#include "PcCalculator/ForteTable.h"
#include "PcCalculator/PCSetClass.h"
#include "PdfViewer/ui/PdfExporter.h"
#include "AnalysisViewer/ui/AnalysisExporter.h"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QProgressDialog>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QCursor>
#include <QSettings>
#include <QStandardPaths>
#include <algorithm>
#include <QIODevice>
#include <QCloseEvent>
#include <optional>
#include <QEvent>
#include <QHoverEvent>
#include <QKeyEvent>
#include <QKeySequence>
#include <QMouseEvent>
#include <QShortcut>
#include <QTimer>
#include <QToolButton>
#include <QResizeEvent>
#include <QStackedWidget>
#include <QString>
#include <QStringList>
#include <QTabBar>
#include <QtGlobal>

namespace {
constexpr int kMinSetSize = 3;
constexpr int kMaxSetSize = 9;

QString readResourceText(const QString &path)
{
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly | QIODevice::Text)) return QString();
    return QString::fromUtf8(file.readAll());
}

QStringList sizeNames()
{
    return {
        MainWindow::tr("Трихорды"),
        MainWindow::tr("Тетрахорды"),
        MainWindow::tr("Пентахорды"),
        MainWindow::tr("Гексахорды"),
        MainWindow::tr("Гептахорды"),
        MainWindow::tr("Октахорды"),
        MainWindow::tr("Нонахорды")
    };
}

QStringList filterItems()
{
    QStringList items = sizeNames();
    items.prepend(MainWindow::tr("Все наборы"));
    return items;
}

int setSizeForFilter(int index)
{
    return index <= 0 ? 0 : index + kMinSetSize - 1;
}

QString forteTableHtml(int setSize)
{
    constexpr const char *kHeaderBg  = "#252a33";
    constexpr const char *kRowBgEven = "#1c1f26";
    constexpr const char *kRowBgOdd  = "#171a21";
    constexpr const char *kAccent    = "#6c8cff";
    constexpr const char *kMuted     = "#8b93a1";
    constexpr const char *kText      = "#e6e8ec";

    QStringList rows;
    const int count = static_cast<int>(PCCalc::forteTable.size());
    int shown = 0;
    for(int i = 0; i < count; ++i){
        const PCSetClass &setClass = PCCalc::forteTable[i];

        PCPitches pcs;
        pcs = setClass;
        if(setSize != 0 && static_cast<int>(pcs.size()) != setSize) continue;

        const QString forte = QString::fromStdString(setClass.getForteNumber());
        const QString zMate = QString::fromStdString(setClass.getZMateNumber());
        const QString bg = shown % 2 == 0 ? QString::fromLatin1(kRowBgEven) : QString::fromLatin1(kRowBgOdd);
        ++shown;

        rows << QStringLiteral(
                    "<tr bgcolor=\"%1\">"
                    "<td><span style=\"color:%2;font-weight:600;\">%3</span></td>"
                    "<td><span style=\"color:%4;\">%5</span></td>"
                    "<td><span style=\"color:%6;\">%7</span></td>"
                    "<td><span style=\"color:%8;\">%9</span></td>"
                    "</tr>")
                    .arg(bg,
                         QString::fromLatin1(kAccent), forte,
                         QString::fromLatin1(kMuted), QString::number(pcs.size()),
                         QString::fromLatin1(kText), QString::fromStdString(pcs.toString()),
                         QString::fromLatin1(kMuted), zMate.isEmpty() ? QStringLiteral("—") : zMate);
    }

    const QString heading = setSize == 0
        ? MainWindow::tr("Полная таблица Форта")
        : MainWindow::tr("Таблица Форта: %1").arg(sizeNames().at(setSize - kMinSetSize));

    return QStringLiteral(
               "<h3>%1</h3>"
               "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"7\" border=\"0\">"
               "<tr bgcolor=\"%2\">"
               "<th align=\"left\"><span style=\"color:%3;\">%4</span></th>"
               "<th align=\"left\"><span style=\"color:%3;\">%5</span></th>"
               "<th align=\"left\"><span style=\"color:%3;\">%6</span></th>"
               "<th align=\"left\"><span style=\"color:%3;\">%7</span></th>"
               "</tr>"
               "%8"
               "</table>")
        .arg(heading,
             QString::fromLatin1(kHeaderBg),
             QString::fromLatin1(kMuted),
             MainWindow::tr("Номер Форта"),
             MainWindow::tr("Размер"),
             MainWindow::tr("Простая форма"),
             MainWindow::tr("Z-mate"),
             rows.join(QLatin1Char('\n')));
}
}

namespace {
constexpr const char *kProjectSuffix = "ttan";

QString normalizedPath(const QString &path)
{
    return QDir::cleanPath(QFileInfo(path).absoluteFilePath());
}

QString chooseProjectPath(const QString &title, const QString &acceptText, const QString &suggestedPath)
{
    const QString lastDirectoryKey = QStringLiteral("paths/lastDirectory");
    QSettings settings;
    const QString startDirectory = suggestedPath.isEmpty()
        ? settings.value(lastDirectoryKey,
                         QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).toString()
        : QFileInfo(suggestedPath).absolutePath();

    QFileDialog dialog(nullptr, title, startDirectory);
    dialog.setWindowModality(Qt::ApplicationModal);
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setFileMode(QFileDialog::AnyFile);
    dialog.setNameFilter(MainWindow::tr("Проекты Twelve Tone Lab (*.ttan)"));
    dialog.setDefaultSuffix(QString::fromLatin1(kProjectSuffix));
    dialog.setLabelText(QFileDialog::Accept, acceptText);
    dialog.selectFile(suggestedPath.isEmpty() ? MainWindow::tr("Без названия") : QFileInfo(suggestedPath).fileName());
    if(dialog.exec() != QDialog::Accepted || dialog.selectedFiles().isEmpty()) return QString();

    QString path = QFileInfo(dialog.selectedFiles().first()).absoluteFilePath();
    if(QFileInfo(path).suffix().compare(QLatin1String(kProjectSuffix), Qt::CaseInsensitive) != 0){
        path += QLatin1Char('.');
        path += QLatin1String(kProjectSuffix);
        if(QFileInfo::exists(path)){
            const auto answer = QMessageBox::question(
                nullptr, MainWindow::tr("Файл уже существует"),
                MainWindow::tr("Файл «%1» уже существует. Заменить его?").arg(QFileInfo(path).fileName()),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
            if(answer != QMessageBox::Yes) return QString();
        }
    }

    settings.setValue(lastDirectoryKey, QFileInfo(path).absolutePath());
    return path;
}

QString chooseExportPdfPath(const QString &title, const QString &suggestedName)
{
    const QString directoryKey = QStringLiteral("paths/lastExportDirectory");
    QSettings settings;
    const QString startDirectory = settings.value(
        directoryKey, QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).toString();

    QFileDialog dialog(nullptr, title, startDirectory);
    dialog.setWindowModality(Qt::ApplicationModal);
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setFileMode(QFileDialog::AnyFile);
    dialog.setNameFilter(MainWindow::tr("Документы PDF (*.pdf)"));
    dialog.setDefaultSuffix(QStringLiteral("pdf"));
    dialog.setLabelText(QFileDialog::Accept, MainWindow::tr("Экспортировать"));
    dialog.selectFile(suggestedName);
    if(dialog.exec() != QDialog::Accepted || dialog.selectedFiles().isEmpty()) return QString();

    QString path = QFileInfo(dialog.selectedFiles().first()).absoluteFilePath();
    if(QFileInfo(path).suffix().compare(QStringLiteral("pdf"), Qt::CaseInsensitive) != 0){
        path += QStringLiteral(".pdf");
        if(QFileInfo::exists(path)){
            const auto answer = QMessageBox::question(
                nullptr, MainWindow::tr("Файл уже существует"),
                MainWindow::tr("Файл «%1» уже существует. Заменить его?").arg(QFileInfo(path).fileName()),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
            if(answer != QMessageBox::Yes) return QString();
        }
    }

    settings.setValue(directoryKey, QFileInfo(path).absolutePath());
    return path;
}
}

MainWindow::MainWindow(QWidget *parent)
: QMainWindow(parent), ui(new Ui_MainWindow){
    Q_INIT_RESOURCE(core_resources);

    ui->setupUi(this);

    ui->fileTabs->setExpanding(false);
    ui->fileTabs->setMovable(false);
    ui->fileTabs->setDrawBase(false);
    ui->fileTabs->setElideMode(Qt::ElideRight);
    ui->fileTabs->setUsesScrollButtons(true);
    ui->fileTabs->setDocumentMode(true);
    connect(ui->fileTabs, &QTabBar::currentChanged,
            ui->workspaceStack, &QStackedWidget::setCurrentIndex);
    ui->fileTabs->setMouseTracking(true);
    ui->fileTabs->installEventFilter(this);

    auto addTabShortcut = [this](const QKeySequence &sequence, int step){
        connect(new QShortcut(sequence, this), &QShortcut::activated, this, [this, step]{ switchTab(step); });
    };
    addTabShortcut(QKeySequence(Qt::CTRL | Qt::Key_Tab), 1);
    addTabShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Tab), -1);
    addTabShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Backtab), -1);

    m_menuBar = new MainMenuBar(this);
    setMenuBar(m_menuBar);

    auto *placeholder = new QWidget(ui->centralwidget);
    delete ui->mainLayout->replaceWidget(ui->workspaceStack, placeholder);
    ui->workspaceStack->setStyleSheet(styleSheet());
    m_zoomView = new ZoomView(ui->workspaceStack, ui->centralwidget);
    delete ui->mainLayout->replaceWidget(placeholder, m_zoomView);
    delete placeholder;

    m_homePage = new HomePage(ui->centralwidget);
    connect(m_homePage, &HomePage::newRequested,       this, &MainWindow::newFile);
    connect(m_homePage, &HomePage::openRequested,      this, &MainWindow::openFile);
    connect(m_homePage, &HomePage::recentRequested,    this, &MainWindow::openFileAt);
    connect(m_homePage, &HomePage::helpRequested,      this, &MainWindow::showHelp);
    connect(m_homePage, &HomePage::shortcutsRequested, this, &MainWindow::showShortcuts);

    m_helpOverlay = new HelpOverlay(ui->centralwidget);
    m_helpOverlay->setFilterItems(filterItems());

    connect(m_helpOverlay, &HelpOverlay::filterChanged, this, [this](int index){
        m_helpFilterIndex = index;
        renderHelp();
    });

    m_inputOverlay = new InputOverlay(ui->centralwidget);
    connect(ui->fileTabs, &QTabBar::currentChanged, m_inputOverlay, &QWidget::hide);
    m_confirmOverlay = new ConfirmOverlay(ui->centralwidget);
    m_settingsOverlay = new SettingsOverlay(ui->centralwidget);
    connect(m_settingsOverlay, &SettingsOverlay::changed, this, &MainWindow::applySettings);
    connectSetMenu();
    connectEditMenu();

    m_autosaveTimer = new QTimer(this);
    connect(m_autosaveTimer, &QTimer::timeout, this, &MainWindow::autosave);

    connect(m_menuBar, &MainMenuBar::newRequested,       this, &MainWindow::newFile);
    connect(m_menuBar, &MainMenuBar::openRequested,      this, &MainWindow::openFile);
    connect(m_menuBar, &MainMenuBar::recentRequested,    this, &MainWindow::openFileAt);
    connect(m_menuBar, &MainMenuBar::saveRequested,      this, &MainWindow::saveCurrentFile);
    connect(m_menuBar, &MainMenuBar::saveAsRequested,    this, &MainWindow::saveCurrentFileAs);
    connect(m_menuBar, &MainMenuBar::importPdfRequested, this, &MainWindow::importPdf);
    connect(m_menuBar, &MainMenuBar::importMidiRequested, this, &MainWindow::importMidi);
    connect(m_menuBar, &MainMenuBar::exportPdfRequested, this, &MainWindow::exportPdf);
    connect(m_menuBar, &MainMenuBar::exportAnalysisRequested, this, &MainWindow::exportAnalysis);
    connect(m_menuBar, &MainMenuBar::settingsRequested,  this, &MainWindow::showSettings);
    connect(m_menuBar, &MainMenuBar::fileMenuAboutToShow, this, [this]{
        DocumentWorkspace *workspace = currentWorkspace();
        m_menuBar->setExportPdfEnabled(workspace && workspace->context()->getPdf().data != nullptr);
        m_menuBar->setExportAnalysisEnabled(
            workspace && AnalysisExporter::hasContent(workspace->context()->getAnalysis(),
                                                      workspace->context()->getResults()));
    });
    connect(m_menuBar, &MainMenuBar::closeTabRequested,  this, [this]{
        closeFileTab(ui->fileTabs->currentIndex());
    });
    connect(m_menuBar, &MainMenuBar::exitRequested,      this, &QWidget::close);
    connect(m_menuBar, &MainMenuBar::helpRequested,      this, &MainWindow::showHelp);
    connect(m_menuBar, &MainMenuBar::shortcutsRequested, this, &MainWindow::showShortcuts);
    connect(m_menuBar, &MainMenuBar::aboutRequested,     this, &MainWindow::showAbout);
    connect(m_menuBar, &MainMenuBar::leftPanelToggled,    this, &MainWindow::setLeftPanelVisible);
    connect(m_menuBar, &MainMenuBar::rightPanelToggled,   this, &MainWindow::setRightPanelVisible);
    connect(m_menuBar, &MainMenuBar::resultsPanelToggled, this, &MainWindow::setResultsPanelVisible);
    connect(m_menuBar, &MainMenuBar::zoomInRequested,     this, [this]{ m_zoomView->zoomIn(); saveZoomLevel(); });
    connect(m_menuBar, &MainMenuBar::zoomOutRequested,    this, [this]{ m_zoomView->zoomOut(); saveZoomLevel(); });
    connect(m_menuBar, &MainMenuBar::zoomResetRequested,  this, [this]{ m_zoomView->resetZoom(); saveZoomLevel(); });
    connect(m_menuBar, &MainMenuBar::fullScreenRequested, this, &MainWindow::toggleFullScreen);
    applySettings();
    updateHomeVisibility();
}

MainWindow::~MainWindow(){
    delete ui;
}

void MainWindow::resizeEvent(QResizeEvent *event){
    QMainWindow::resizeEvent(event);
    if(m_homePage) m_homePage->setGeometry(ui->centralwidget->rect());
    if(m_helpOverlay) m_helpOverlay->setGeometry(ui->centralwidget->rect());
    if(m_inputOverlay) m_inputOverlay->setGeometry(ui->centralwidget->rect());
    if(m_confirmOverlay) m_confirmOverlay->setGeometry(ui->centralwidget->rect());
    if(m_settingsOverlay) m_settingsOverlay->setGeometry(ui->centralwidget->rect());
}

void MainWindow::keyPressEvent(QKeyEvent *event){
    if(event->key() == Qt::Key_Escape){
        if(DocumentWorkspace *workspace = currentWorkspace()) workspace->clearPanelFocus();
        return;
    }
    const bool plain = !(event->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier));
    const bool covered = m_helpOverlay->isVisible() || m_inputOverlay->isVisible()
                      || m_confirmOverlay->isVisible() || m_settingsOverlay->isVisible();
    DocumentWorkspace *workspace = currentWorkspace();
    if(plain && !covered && workspace && (workspace->handlePdfKey(event->key()) || workspace->handleMidiKey(event->key()))){
        event->accept();
        return;
    }
    QMainWindow::keyPressEvent(event);
}

void MainWindow::closeEvent(QCloseEvent *event){
    const std::vector<DocumentWorkspace *> all = workspaces();
    const bool anyModified = std::any_of(all.begin(), all.end(), [](DocumentWorkspace *workspace){
        return workspace->context()->isModified();
    });
    if(m_closeConfirmed || !anyModified){
        event->accept();
        return;
    }
    event->ignore();
    if(m_confirmOverlay->isVisible()) return;
    resolveUnsaved(all, [this]{
        m_closeConfirmed = true;
        close();
    });
}

std::vector<DocumentWorkspace *> MainWindow::workspaces() const{
    std::vector<DocumentWorkspace *> result;
    for(int i = 0; i < ui->workspaceStack->count(); ++i)
        if(auto *workspace = qobject_cast<DocumentWorkspace *>(ui->workspaceStack->widget(i)))
            result.push_back(workspace);
    return result;
}

int MainWindow::addFileTab(const QString &title, const QString &path){
    auto *workspace = new DocumentWorkspace(ui->workspaceStack);
    workspace->context()->setName(title.toStdString());
    workspace->context()->setPath(path.toStdString());
    applyPanelVisibility(workspace);
    ui->workspaceStack->addWidget(workspace);

    const int defaultMatrix = AppSettings::defaultMatrixType();
    if(defaultMatrix >= 0)
        workspace->calcWidget()->selectMatrixType(static_cast<PCCalc::MatrixType>(defaultMatrix));

    connect(workspace, &DocumentWorkspace::modifiedChanged, this, [this, workspace]{
        updateTabTitle(workspace);
    });

    const int index = ui->fileTabs->addTab(title);

    auto *closeButton = new QToolButton(ui->fileTabs);
    closeButton->setObjectName(QStringLiteral("tabCloseButton"));
    closeButton->setText(QStringLiteral("\u2715"));
    closeButton->setToolTip(tr("Закрыть вкладку"));
    closeButton->setFixedSize(20, 20);
    closeButton->setCursor(Qt::PointingHandCursor);
    closeButton->setFocusPolicy(Qt::NoFocus);
    ui->fileTabs->setTabButton(index, QTabBar::RightSide, closeButton);
    closeButton->hide();
    connect(closeButton, &QToolButton::clicked, this, [this, workspace]{
        closeFileTab(ui->workspaceStack->indexOf(workspace));
    });

    ui->fileTabs->setCurrentIndex(index);
    updateHomeVisibility();
    return index;
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event){
    if(watched == ui->fileTabs){
        switch(event->type()){
        case QEvent::MouseMove:
            showCloseButtonOnly(ui->fileTabs->tabAt(static_cast<QMouseEvent *>(event)->position().toPoint()));
            break;
        case QEvent::HoverMove:
            showCloseButtonOnly(ui->fileTabs->tabAt(static_cast<QHoverEvent *>(event)->position().toPoint()));
            break;
        case QEvent::Leave:
        case QEvent::HoverLeave:
            showCloseButtonOnly(-1);
            break;
        default:
            break;
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::showCloseButtonOnly(int index){
    for(int i = 0; i < ui->fileTabs->count(); ++i)
        if(QWidget *button = ui->fileTabs->tabButton(i, QTabBar::RightSide))
            button->setVisible(i == index);
}

void MainWindow::switchTab(int step){
    const int count = ui->fileTabs->count();
    if(count < 2 || m_confirmOverlay->isVisible()) return;
    ui->fileTabs->setCurrentIndex((ui->fileTabs->currentIndex() + step + count) % count);
}

void MainWindow::updateTabTitle(DocumentWorkspace *workspace){
    const int index = ui->workspaceStack->indexOf(workspace);
    if(index < 0) return;
    const PCContext *context = workspace->context();
    QString title = QString::fromStdString(context->getName());
    if(context->isModified()) title += QLatin1Char('*');
    ui->fileTabs->setTabText(index, title);
}

void MainWindow::closeFileTab(int index){
    if(m_confirmOverlay->isVisible()) return;
    auto *workspace = qobject_cast<DocumentWorkspace *>(ui->workspaceStack->widget(index));
    if(!workspace) return;
    resolveUnsaved({workspace}, [this, workspace]{ removeFileTab(workspace); });
}

void MainWindow::removeFileTab(DocumentWorkspace *workspace){
    const int index = ui->workspaceStack->indexOf(workspace);
    if(index < 0) return;
    ui->workspaceStack->removeWidget(workspace);
    ui->fileTabs->removeTab(index);
    workspace->deleteLater();
    updateHomeVisibility();
}

void MainWindow::resolveUnsaved(std::vector<DocumentWorkspace *> pending, std::function<void()> onResolved){
    while(!pending.empty() && !pending.front()->context()->isModified())
        pending.erase(pending.begin());
    if(pending.empty()){
        onResolved();
        return;
    }

    DocumentWorkspace *workspace = pending.front();
    ui->fileTabs->setCurrentIndex(ui->workspaceStack->indexOf(workspace));
    const QString name = QString::fromStdString(workspace->context()->getName());
    m_confirmOverlay->open(tr("Несохранённые изменения"),
                           tr("Сохранить изменения в «%1»?").arg(name),
                           [this, workspace, pending, onResolved](ConfirmOverlay::Choice choice) mutable {
        if(choice == ConfirmOverlay::Cancel) return;
        if(choice == ConfirmOverlay::Save && !saveWorkspace(workspace)) return;
        pending.erase(pending.begin());
        resolveUnsaved(std::move(pending), std::move(onResolved));
    });
}

bool MainWindow::saveWorkspace(DocumentWorkspace *workspace){
    PCContext *context = workspace->context();
    if(!context->hasPath()) return saveWorkspaceAs(workspace);
    return writeWorkspace(workspace, QString::fromStdString(context->getPath()));
}

bool MainWindow::saveWorkspaceAs(DocumentWorkspace *workspace){
    PCContext *context = workspace->context();
    const QString suggested = context->hasPath() ? QString::fromStdString(context->getPath()) : QString();
    const QString chosen = chooseProjectPath(tr("Сохранить как"), tr("Сохранить"), suggested);
    if(chosen.isEmpty()) return false;

    const QString path = normalizedPath(chosen);
    for(DocumentWorkspace *other : workspaces()){
        if(other == workspace || other->context()->getPath() != path.toStdString()) continue;
        QMessageBox::warning(this, tr("Сохранить как"),
                             tr("Файл «%1» уже открыт в другой вкладке.").arg(QFileInfo(path).fileName()));
        return false;
    }
    return writeWorkspace(workspace, path);
}

bool MainWindow::writeWorkspace(DocumentWorkspace *workspace, const QString &path){
    QString error;
    if(!ProjectFile::save(path, workspace->snapshot(), &error)){
        QMessageBox::warning(this, tr("Сохранение"),
                             tr("Не удалось сохранить «%1».\n%2").arg(QFileInfo(path).fileName(), error));
        return false;
    }

    PCContext *context = workspace->context();
    context->setPath(path.toStdString());
    context->setName(QFileInfo(path).fileName().toStdString());
    workspace->markSaved();
    updateTabTitle(workspace);
    RecentFiles::add(path);
    return true;
}

void MainWindow::newFile(){
    if(m_confirmOverlay->isVisible()) return;

    const QString chosen = chooseProjectPath(tr("Создать файл"), tr("Создать"), QString());
    if(chosen.isEmpty()) return;
    const QString path = normalizedPath(chosen);
    if(activateFile(path)) return;

    QString error;
    if(!ProjectFile::save(path, PCSnapshot(), &error)){
        QMessageBox::warning(this, tr("Создать файл"),
                             tr("Не удалось создать «%1».\n%2").arg(QFileInfo(path).fileName(), error));
        return;
    }
    RecentFiles::add(path);
    addFileTab(QFileInfo(path).fileName(), path);
}

bool MainWindow::activateFile(const QString &path){
    for(DocumentWorkspace *workspace : workspaces()){
        if(workspace->context()->getPath() != path.toStdString()) continue;
        ui->fileTabs->setCurrentIndex(ui->workspaceStack->indexOf(workspace));
        return true;
    }
    return false;
}

void MainWindow::openFileAt(const QString &path){
    if(m_confirmOverlay->isVisible()) return;
    const QString normalized = normalizedPath(path);
    if(activateFile(normalized)) return;

    QString error;
    const std::optional<PCSnapshot> snapshot = ProjectFile::load(normalized, &error);
    if(!snapshot){
        QMessageBox::warning(this, tr("Открыть файл"),
                             tr("Не удалось открыть «%1».\n%2").arg(QFileInfo(normalized).fileName(), error));
        if(!QFileInfo::exists(normalized)){
            RecentFiles::remove(normalized);
            m_homePage->refreshRecent();
        }
        return;
    }

    const int index = addFileTab(QFileInfo(normalized).fileName(), normalized);
    if(auto *workspace = qobject_cast<DocumentWorkspace *>(ui->workspaceStack->widget(index)))
        workspace->restore(*snapshot);
    RecentFiles::add(normalized);
}

void MainWindow::updateHomeVisibility(){
    const bool empty = ui->fileTabs->count() == 0;
    if(empty) m_homePage->refreshRecent();
    m_homePage->setVisible(empty);
    ui->fileTabs->setVisible(!empty);
    m_zoomView->setVisible(!empty);
    m_menuBar->setImportEnabled(!empty);
}

void MainWindow::openFile(){
    if(m_confirmOverlay->isVisible()) return;

    const QString directoryKey = QStringLiteral("paths/lastDirectory");
    QSettings settings;
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Открыть файл"),
        settings.value(directoryKey,
                       QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).toString(),
        tr("Проекты Twelve Tone Lab (*.ttan)"));
    if(path.isEmpty()) return;
    settings.setValue(directoryKey, QFileInfo(path).absolutePath());
    openFileAt(path);
}

void MainWindow::saveCurrentFile(){
    if(m_confirmOverlay->isVisible()) return;
    if(DocumentWorkspace *workspace = currentWorkspace()) saveWorkspace(workspace);
}

void MainWindow::saveCurrentFileAs(){
    if(m_confirmOverlay->isVisible()) return;
    if(DocumentWorkspace *workspace = currentWorkspace()) saveWorkspaceAs(workspace);
}

void MainWindow::importPdf(){
    DocumentWorkspace *workspace = currentWorkspace();
    if(!workspace || m_confirmOverlay->isVisible()) return;

    const QString directoryKey = QStringLiteral("paths/lastPdfDirectory");
    QSettings settings;
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Импорт PDF"),
        settings.value(directoryKey,
                       QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).toString(),
        tr("Документы PDF (*.pdf *.PDF)"));
    if(path.isEmpty()) return;
    settings.setValue(directoryKey, QFileInfo(path).absolutePath());

    if(!workspace->importPdf(path)){
        QMessageBox::warning(this, tr("Импорт PDF"),
                             tr("Не удалось открыть «%1». Файл повреждён, защищён паролем или не является PDF.")
                                 .arg(QFileInfo(path).fileName()));
        return;
    }
    m_menuBar->showLeftPanel();
}

void MainWindow::importMidi(){
    DocumentWorkspace *workspace = currentWorkspace();
    if(!workspace || m_confirmOverlay->isVisible()) return;

    const QString directoryKey = QStringLiteral("paths/lastMidiDirectory");
    QSettings settings;
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Импорт MIDI"),
        settings.value(directoryKey,
                       QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).toString(),
        tr("Файлы MIDI (*.mid *.midi *.MID *.MIDI)"));
    if(path.isEmpty()) return;
    settings.setValue(directoryKey, QFileInfo(path).absolutePath());

    if(!workspace->importMidi(path)){
        QMessageBox::warning(this, tr("Импорт MIDI"),
                             tr("Не удалось открыть «%1». Файл повреждён или его формат не поддерживается.")
                                 .arg(QFileInfo(path).fileName()));
        return;
    }
    m_menuBar->showLeftPanel();
}

void MainWindow::exportPdf(){
    DocumentWorkspace *workspace = currentWorkspace();
    if(!workspace || m_confirmOverlay->isVisible()) return;

    const PdfState pdf = workspace->context()->getPdf();
    if(!pdf.data){
        QMessageBox::information(this, tr("Экспорт PDF"), tr("Сначала импортируйте PDF."));
        return;
    }

    const QString baseName = QFileInfo(QString::fromStdString(pdf.path)).completeBaseName();
    const QString path = chooseExportPdfPath(
        tr("Экспорт PDF"),
        baseName.isEmpty() ? tr("Без названия.pdf") : tr("%1 (с пометками).pdf").arg(baseName));
    if(path.isEmpty()) return;

    QProgressDialog dialog(tr("Экспорт PDF…"), tr("Отмена"), 0, 1, this);
    dialog.setWindowTitle(tr("Экспорт PDF"));
    dialog.setWindowModality(Qt::WindowModal);
    dialog.setMinimumDuration(400);
    dialog.setAutoClose(false);
    dialog.setAutoReset(false);

    QString error;
    const PdfExporter::Status status = PdfExporter::exportPdf(pdf, path, &error, [&dialog](int done, int total){
        dialog.setMaximum(total);
        dialog.setValue(done);
        QCoreApplication::processEvents();
        return !dialog.wasCanceled();
    });
    dialog.close();

    const QString name = QFileInfo(path).fileName();
    switch(status){
    case PdfExporter::Status::Ok:
        statusBar()->showMessage(tr("PDF сохранён: %1").arg(name), 5000);
        break;
    case PdfExporter::Status::Cancelled:
        break;
    case PdfExporter::Status::BadSource:
    case PdfExporter::Status::WriteFailed:
        QMessageBox::warning(this, tr("Экспорт PDF"), tr("Не удалось сохранить «%1».\n%2").arg(name, error));
        break;
    }
}

void MainWindow::exportAnalysis(){
    DocumentWorkspace *workspace = currentWorkspace();
    if(!workspace || m_confirmOverlay->isVisible()) return;

    const PCContext *context = workspace->context();
    if(!AnalysisExporter::hasContent(context->getAnalysis(), context->getResults())){
        QMessageBox::information(this, tr("Экспорт анализа"),
                                 tr("На полотне анализа нет блоков. Добавьте результаты или текст."));
        return;
    }

    const QString title = QFileInfo(QString::fromStdString(context->getName())).completeBaseName();
    const QString path = chooseExportPdfPath(
        tr("Экспорт анализа"),
        title.isEmpty() ? tr("Анализ.pdf") : tr("%1 (анализ).pdf").arg(title));
    if(path.isEmpty()) return;

    QString error;
    QGuiApplication::setOverrideCursor(QCursor(Qt::WaitCursor));
    const AnalysisExporter::Status status = AnalysisExporter::exportPdf(
        context->getAnalysis(), context->getResults(), title, path, &error);
    QGuiApplication::restoreOverrideCursor();

    const QString name = QFileInfo(path).fileName();
    if(status == AnalysisExporter::Status::Ok)
        statusBar()->showMessage(tr("Анализ сохранён: %1").arg(name), 5000);
    else
        QMessageBox::warning(this, tr("Экспорт анализа"), tr("Не удалось сохранить «%1».\n%2").arg(name, error));
}

void MainWindow::showSettings(){
    if(m_confirmOverlay->isVisible()) return;
    m_helpOverlay->hide();
    m_inputOverlay->hide();
    m_settingsOverlay->open();
}

void MainWindow::applySettings(){
    m_zoomView->setLevel(AppSettings::zoomLevel());

    RecentFiles::trim();
    m_homePage->refreshRecent();

    for(DocumentWorkspace *workspace : workspaces())
        workspace->applySettings();

    if(AppSettings::autosaveEnabled()){
        m_autosaveTimer->setInterval(AppSettings::autosaveMinutes() * 60 * 1000);
        m_autosaveTimer->start();
    }
    else m_autosaveTimer->stop();
}

void MainWindow::saveZoomLevel(){
    AppSettings::setZoomLevel(m_zoomView->level());
}

void MainWindow::autosave(){
    if(m_confirmOverlay->isVisible()) return;

    int saved = 0;
    for(DocumentWorkspace *workspace : workspaces()){
        PCContext *context = workspace->context();
        if(!context->isModified() || !context->hasPath()) continue;

        const QString path = QString::fromStdString(context->getPath());
        QString error;
        if(!ProjectFile::save(path, workspace->snapshot(), &error)){
            statusBar()->showMessage(
                tr("Не удалось выполнить автосохранение «%1»: %2").arg(QFileInfo(path).fileName(), error), 8000);
            continue;
        }
        workspace->markSaved();
        ++saved;
    }
    if(saved > 0) statusBar()->showMessage(tr("Автосохранено файлов: %1").arg(saved), 4000);
}

void MainWindow::setLeftPanelVisible(bool visible){
    m_leftPanelVisible = visible;
    applyPanelVisibilityToAll();
}

void MainWindow::setRightPanelVisible(bool visible){
    m_rightPanelVisible = visible;
    applyPanelVisibilityToAll();
}

void MainWindow::setResultsPanelVisible(bool visible){
    m_resultsPanelVisible = visible;
    applyPanelVisibilityToAll();
}

void MainWindow::applyPanelVisibility(DocumentWorkspace *workspace){
    workspace->setLeftPanelVisible(m_leftPanelVisible);
    workspace->setRightPanelVisible(m_rightPanelVisible);
    workspace->setResultsPanelVisible(m_resultsPanelVisible);
}

void MainWindow::applyPanelVisibilityToAll(){
    for(int i = 0; i < ui->workspaceStack->count(); ++i)
        if(auto *workspace = qobject_cast<DocumentWorkspace *>(ui->workspaceStack->widget(i)))
            applyPanelVisibility(workspace);
}

void MainWindow::toggleFullScreen(){
    setWindowState(windowState() ^ Qt::WindowFullScreen);
}

void MainWindow::connectEditMenu(){
    connect(m_menuBar, &MainMenuBar::undoRequested, this, [this]{
        if(DocumentWorkspace *workspace = currentWorkspace()) workspace->undo();
    });
    connect(m_menuBar, &MainMenuBar::redoRequested, this, [this]{
        if(DocumentWorkspace *workspace = currentWorkspace()) workspace->redo();
    });
    connect(m_menuBar, &MainMenuBar::copyRequested, this, [this](int field){
        if(PCCalcWidget *calc = currentCalcWidget())
            calc->copyToClipboard(static_cast<PCCalcWidget::CopyField>(field));
    });
    connect(m_menuBar, &MainMenuBar::pasteRequested, this, [this]{
        if(PCCalcWidget *calc = currentCalcWidget()) calc->pasteSet();
    });
    connect(m_menuBar, &MainMenuBar::clearSetRequested, this, [this]{
        if(PCCalcWidget *calc = currentCalcWidget()) calc->clearSet();
    });
}

DocumentWorkspace *MainWindow::currentWorkspace() const{
    return qobject_cast<DocumentWorkspace *>(ui->workspaceStack->currentWidget());
}

void MainWindow::connectSetMenu(){
    connect(m_menuBar, &MainMenuBar::applyInputRequested, this, [this]{
        if(PCCalcWidget *calc = currentCalcWidget()) calc->userSetInputApply();
    });
    connect(m_menuBar, &MainMenuBar::transposeRequested, this, [this](int steps){
        if(PCCalcWidget *calc = currentCalcWidget()) calc->rotateSet(steps);
    });
    connect(m_menuBar, &MainMenuBar::invertRequested, this, [this]{
        if(PCCalcWidget *calc = currentCalcWidget()) calc->invertSet();
    });
    connect(m_menuBar, &MainMenuBar::subsetsRequested, this, [this](int size){
        if(PCCalcWidget *calc = currentCalcWidget()) calc->selectSubsetSize(size);
    });
    connect(m_menuBar, &MainMenuBar::supsetsRequested, this, [this](int size){
        if(PCCalcWidget *calc = currentCalcWidget()) calc->selectSupsetSize(size);
    });
    connect(m_menuBar, &MainMenuBar::recordRequested, this, [this]{
        if(PCCalcWidget *calc = currentCalcWidget()) calc->recordResult();
    });

    connect(m_menuBar, &MainMenuBar::matrixRequested, this, [this](int type){
        if(PCCalcWidget *calc = currentCalcWidget())
            calc->selectMatrixType(static_cast<PCCalc::MatrixType>(type));
    });
    connect(m_menuBar, &MainMenuBar::rowMenuAboutToShow, this, [this]{
        if(PCCalcWidget *calc = currentCalcWidget())
            m_menuBar->setMatrixType(static_cast<int>(calc->matrixType()));
    });
    connect(m_menuBar, &MainMenuBar::transposeByIntervalRequested, this, &MainWindow::askTransposition);
    connect(m_menuBar, &MainMenuBar::forteSearchRequested,         this, &MainWindow::askForteNumber);
}

PCCalcWidget *MainWindow::currentCalcWidget() const{
    auto *workspace = qobject_cast<DocumentWorkspace *>(ui->workspaceStack->currentWidget());
    return workspace ? workspace->calcWidget() : nullptr;
}

void MainWindow::askTransposition(){
    m_inputOverlay->open(tr("Транспонировать"), tr("Интервал в полутонах, например -5"),
                         tr("Введите целое число"), [this](const QString &text){
        bool ok = false;
        const int steps = text.toInt(&ok);
        PCCalcWidget *calc = currentCalcWidget();
        if(!ok || !calc) return false;
        calc->rotateSet(steps % 12);
        return true;
    });
}

void MainWindow::askForteNumber(){
    m_inputOverlay->open(tr("Найти по номеру Форте"), tr("Например 4-z29"),
                         tr("Набор с таким номером не найден"), [this](const QString &text){
        const std::string number = text.toStdString();
        PCCalcWidget *calc = currentCalcWidget();
        if(!calc || !PCCalc::PCValNum(number) || !PCCalc::forteNumberCorrect(number)) return false;
        calc->applyForteNumber(text);
        return true;
    });
}

void MainWindow::showHelp(){
    m_helpMarkdown = readResourceText(QStringLiteral(":/data/help/helpMsg.md"));
    renderHelp();
}

void MainWindow::renderHelp(){
    m_helpOverlay->showMarkdown(tr("Справка"),
                                m_helpMarkdown,
                                forteTableHtml(setSizeForFilter(m_helpFilterIndex)),
                                true);
}

void MainWindow::showShortcuts(){
    m_helpOverlay->showHtml(tr("Горячие клавиши"), m_menuBar->shortcutsHtml());
}

void MainWindow::showAbout(){
    const QString html = QStringLiteral("<b>%1</b><br>%2<br><br>%3<br><br>%4<br>Qt %5")
        .arg(QString::fromUtf8(TwelveToneLab::appName),
             tr("Версия %1").arg(QString::fromUtf8(TwelveToneLab::version)),
             tr("Калькулятор звуковысотных классов на основе теории Аллена Форта."),
             tr("Курсовая работа по дисциплине «Конструирование программного обеспечения»."),
             QString::fromUtf8(qVersion()));
    m_helpOverlay->showHtml(tr("О программе"), html);
}
