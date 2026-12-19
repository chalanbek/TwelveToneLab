#include "MainMenuBar.h"
#include "core/RecentFiles.h"

#include <QAction>
#include <QActionGroup>
#include <QFileInfo>
#include <QDir>
#include <QKeySequence>
#include <QList>
#include <QMenu>
#include <QStringList>

namespace {
constexpr const char *kHeaderBg   = "#252a33";
constexpr const char *kRowBgEven  = "#1c1f26";
constexpr const char *kRowBgOdd   = "#171a21";
constexpr const char *kAccent     = "#6c8cff";
constexpr const char *kText       = "#e6e8ec";
constexpr const char *kMuted      = "#8b93a1";
constexpr const char *kSeparator  = "#5b6270";

struct ShortcutRow {
    QString path;
    QStringList keys;
};

QAction *addItem(QMenu *menu, const QString &text, const QKeySequence &shortcut = QKeySequence())
{
    QAction *action = menu->addAction(text);
    action->setShortcut(shortcut);
    return action;
}

QAction *addCheckItem(QMenu *menu, const QString &text)
{
    QAction *action = menu->addAction(text);
    action->setCheckable(true);
    return action;
}

void collectShortcuts(const QList<QAction *> &actions, const QString &path, QList<ShortcutRow> &rows)
{
    for(QAction *action : actions){
        if(action->isSeparator()) continue;

        const QString text = action->text();
        const QString fullPath = path.isEmpty() ? text : path + QStringLiteral(" → ") + text;

        if(QMenu *submenu = action->menu()){
            collectShortcuts(submenu->actions(), fullPath, rows);
            continue;
        }

        const QKeySequence key = action->shortcut();
        if(key.isEmpty()) continue;

        ShortcutRow row;
        row.path = fullPath;
        row.keys = key.toString(QKeySequence::NativeText).split(QLatin1Char('+'), Qt::SkipEmptyParts);
        rows << row;
    }
}

QString keyBadges(const QStringList &keys)
{
    QStringList badges;
    for(const QString &key : keys){
        badges << QStringLiteral(
                      "<span style=\"background-color:#252a33;color:%1;font-family:monospace;"
                      "font-weight:600;\">&nbsp;%2&nbsp;</span>")
                      .arg(QLatin1String(kText), key.toHtmlEscaped());
    }
    return badges.join(QStringLiteral("<span style=\"color:%1;\"> + </span>").arg(QLatin1String(kSeparator)));
}

QString groupHeaderRow(const QString &title)
{
    return QStringLiteral(
               "<tr><td colspan=\"2\" bgcolor=\"%1\">"
               "<span style=\"color:%2;font-weight:600;font-size:11pt;\">%3</span>"
               "</td></tr>")
        .arg(QLatin1String(kHeaderBg), QLatin1String(kAccent), title.toHtmlEscaped());
}

QString shortcutRowHtml(const ShortcutRow &row, int index)
{
    const QString bg = index % 2 == 0 ? QLatin1String(kRowBgEven) : QLatin1String(kRowBgOdd);
    return QStringLiteral(
               "<tr bgcolor=\"%1\">"
               "<td><span style=\"color:%2;\">%3</span></td>"
               "<td align=\"right\">%4</td>"
               "</tr>")
        .arg(bg, QLatin1String(kText), row.path.toHtmlEscaped(), keyBadges(row.keys));
}
}

MainMenuBar::MainMenuBar(QWidget *parent)
    : QMenuBar(parent)
{
    buildFileMenu();
    buildEditMenu();
    buildSetMenu();
    buildViewMenu();
    buildHelpMenu();
}

QString MainMenuBar::shortcutsHtml() const
{
    QString body;
    for(const QAction *top : actions()){
        QMenu *menu = top->menu();
        if(!menu) continue;

        QList<ShortcutRow> rows;
        collectShortcuts(menu->actions(), QString(), rows);
        if(rows.isEmpty()) continue;

        body += groupHeaderRow(top->text());
        for(int i = 0; i < rows.size(); ++i) body += shortcutRowHtml(rows.at(i), i);
    }

    if(body.isEmpty())
        body = QStringLiteral("<tr><td><span style=\"color:%1;\">%2</span></td></tr>")
                   .arg(QLatin1String(kMuted), tr("Сочетания клавиш не назначены").toHtmlEscaped());

    return QStringLiteral(
               "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"8\" border=\"0\">%1</table>")
        .arg(body);
}

QAction *MainMenuBar::makeAction(QMenu *menu,
                                 const QString &text,
                                 const QKeySequence &shortcut,
                                 void (MainMenuBar::*signal)())
{
    QAction *action = menu->addAction(text);
    action->setShortcut(shortcut);
    connect(action, &QAction::triggered, this, signal);
    return action;
}

void MainMenuBar::buildFileMenu()
{
    QMenu *menu = addMenu(tr("Файл"));
    connect(menu, &QMenu::aboutToShow, this, &MainMenuBar::fileMenuAboutToShow);

    makeAction(menu, tr("Новый"), QKeySequence::New, &MainMenuBar::newRequested);
    makeAction(menu, tr("Открыть…"), QKeySequence::Open, &MainMenuBar::openRequested);

    m_recentMenu = menu->addMenu(tr("Недавние файлы"));
    connect(m_recentMenu, &QMenu::aboutToShow, this, &MainMenuBar::rebuildRecentMenu);
    rebuildRecentMenu();
    menu->addSeparator();

    m_saveAction = makeAction(menu, tr("Сохранить"), QKeySequence::Save, &MainMenuBar::saveRequested);
    makeAction(menu, tr("Сохранить как…"), QKeySequence::SaveAs, &MainMenuBar::saveAsRequested);

    QMenu *importMenu = menu->addMenu(tr("Импорт"));
    m_importPdfAction = makeAction(importMenu, tr("PDF…"), QKeySequence(QStringLiteral("Ctrl+I")),
                                   &MainMenuBar::importPdfRequested);
    m_importMidiAction = makeAction(importMenu, tr("MIDI…"), QKeySequence(QStringLiteral("Ctrl+M")),
                                    &MainMenuBar::importMidiRequested);

    QMenu *exportMenu = menu->addMenu(tr("Экспорт"));
    m_exportPdfAction = makeAction(exportMenu, tr("PDF с пометками…"), QKeySequence(),
                                   &MainMenuBar::exportPdfRequested);
    m_exportPdfAction->setEnabled(false);
    m_exportAnalysisAction = makeAction(exportMenu, tr("Анализ (PDF)…"), QKeySequence(),
                                        &MainMenuBar::exportAnalysisRequested);
    m_exportAnalysisAction->setEnabled(false);
    menu->addSeparator();

    makeAction(menu, tr("Закрыть вкладку"), QKeySequence::Close, &MainMenuBar::closeTabRequested);
    makeAction(menu, tr("Выход"), QKeySequence::Quit, &MainMenuBar::exitRequested);
}

void MainMenuBar::rebuildRecentMenu()
{
    m_recentMenu->clear();
    const QStringList paths = RecentFiles::paths();
    if(paths.isEmpty()){
        addItem(m_recentMenu, tr("Нет недавних файлов"))->setEnabled(false);
        return;
    }

    for(const QString &path : paths){
        QString title = QFileInfo(path).fileName();
        title.replace(QLatin1Char('&'), QStringLiteral("&&"));
        QAction *action = addItem(m_recentMenu, title);
        action->setToolTip(QDir::toNativeSeparators(path));
        action->setStatusTip(QDir::toNativeSeparators(path));
        connect(action, &QAction::triggered, this, [this, path]{ emit recentRequested(path); });
    }
    m_recentMenu->addSeparator();
    QAction *clear = addItem(m_recentMenu, tr("Очистить список"));
    connect(clear, &QAction::triggered, this, []{ RecentFiles::clear(); });
}

void MainMenuBar::buildEditMenu()
{
    QMenu *menu = addMenu(tr("Правка"));

    makeAction(menu, tr("Отменить"), QKeySequence::Undo, &MainMenuBar::undoRequested);
    makeAction(menu, tr("Повторить"), QKeySequence::Redo, &MainMenuBar::redoRequested);
    menu->addSeparator();

    QMenu *copyMenu = menu->addMenu(tr("Копировать"));
    const QStringList copyNames {
        tr("Нормальная форма"), tr("Простая форма"), tr("Номер Форте"), tr("Вектор интервалов")
    };
    for(int field = 0; field < copyNames.size(); ++field)
        connect(addItem(copyMenu, copyNames.at(field)), &QAction::triggered,
                this, [this, field]{ emit copyRequested(field); });

    makeAction(menu, tr("Вставить ряд"), QKeySequence::Paste, &MainMenuBar::pasteRequested);
    menu->addSeparator();

    makeAction(menu, tr("Очистить ряд"), QKeySequence(), &MainMenuBar::clearSetRequested);
    makeAction(menu, tr("Настройки…"), QKeySequence(QStringLiteral("Ctrl+,")), &MainMenuBar::settingsRequested);
}

void MainMenuBar::buildSetMenu()
{
    QMenu *menu = addMenu(tr("Ряд"));
    connect(menu, &QMenu::aboutToShow, this, &MainMenuBar::rowMenuAboutToShow);

    makeAction(menu, tr("Применить ввод"), QKeySequence(), &MainMenuBar::applyInputRequested);

    QMenu *transposeMenu = menu->addMenu(tr("Транспонировать"));
    connect(addItem(transposeMenu, tr("Вверх на 1 полутон"), QKeySequence(QStringLiteral("Ctrl+Up"))),
            &QAction::triggered, this, [this]{ emit transposeRequested(1); });
    connect(addItem(transposeMenu, tr("Вниз на 1 полутон"), QKeySequence(QStringLiteral("Ctrl+Down"))),
            &QAction::triggered, this, [this]{ emit transposeRequested(-1); });
    makeAction(transposeMenu, tr("На произвольный интервал…"), QKeySequence(), &MainMenuBar::transposeByIntervalRequested);

    makeAction(menu, tr("Инвертировать"), QKeySequence(), &MainMenuBar::invertRequested);
    menu->addSeparator();

    makeAction(menu, tr("Найти по номеру Форте…"), QKeySequence::Find, &MainMenuBar::forteSearchRequested);

    const QStringList sizeNames {
        tr("Трихорд"), tr("Тетрахорд"), tr("Пентахорд"), tr("Гексахорд"),
        tr("Гептахорд"), tr("Октахорд"), tr("Нонахорд")
    };

    QMenu *subsetsMenu = menu->addMenu(tr("Подмножества"));
    QMenu *supsetsMenu = menu->addMenu(tr("Надмножества"));
    connect(addItem(subsetsMenu, tr("Нет")), &QAction::triggered,
            this, [this]{ emit subsetsRequested(-1); });
    connect(addItem(supsetsMenu, tr("Нет")), &QAction::triggered,
            this, [this]{ emit supsetsRequested(-1); });
    for(int i = 0; i < sizeNames.size(); ++i){
        const int size = i + 3;
        connect(addItem(subsetsMenu, sizeNames.at(i)), &QAction::triggered,
                this, [this, size]{ emit subsetsRequested(size); });
        connect(addItem(supsetsMenu, sizeNames.at(i)), &QAction::triggered,
                this, [this, size]{ emit supsetsRequested(size); });
    }

    QMenu *matrixMenu = menu->addMenu(tr("Матрица"));
    QActionGroup *matrixGroup = new QActionGroup(this);
    matrixGroup->setExclusive(true);
    const QStringList matrixNames {
        tr("Матрица транспонирования"),
        tr("Матрица инверсии"),
        tr("Транспонирование с инверсией по y"),
        tr("Инверсия с инверсией по y")
    };
    for(int type = 0; type < matrixNames.size(); ++type){
        QAction *action = addCheckItem(matrixMenu, matrixNames.at(type));
        matrixGroup->addAction(action);
        m_matrixActions << action;
        connect(action, &QAction::triggered, this, [this, type]{ emit matrixRequested(type); });
    }
    menu->addSeparator();

    makeAction(menu, tr("Записать результат"), QKeySequence(QStringLiteral("Ctrl+R")), &MainMenuBar::recordRequested);
}

void MainMenuBar::setMatrixType(int type)
{
    for(int i = 0; i < m_matrixActions.size(); ++i)
        m_matrixActions.at(i)->setChecked(i == type);
}

void MainMenuBar::buildViewMenu()
{
    QMenu *menu = addMenu(tr("Вид"));

    QAction *leftPanel = addCheckItem(menu, tr("Левая панель"));
    QAction *rightPanel = addCheckItem(menu, tr("Правая панель"));
    QAction *resultsPanel = addCheckItem(menu, tr("Панель результатов"));
    for(QAction *action : {leftPanel, rightPanel, resultsPanel}) action->setChecked(true);

    connect(leftPanel, &QAction::toggled, this, &MainMenuBar::leftPanelToggled);
    connect(rightPanel, &QAction::toggled, this, &MainMenuBar::rightPanelToggled);
    connect(rightPanel, &QAction::toggled, resultsPanel, &QAction::setEnabled);
    connect(resultsPanel, &QAction::toggled, this, &MainMenuBar::resultsPanelToggled);
    m_leftPanelAction = leftPanel;
    menu->addSeparator();

    QMenu *zoomMenu = menu->addMenu(tr("Масштаб"));
    makeAction(zoomMenu, tr("Увеличить"), QKeySequence(QStringLiteral("Ctrl+=")), &MainMenuBar::zoomInRequested);
    makeAction(zoomMenu, tr("Уменьшить"), QKeySequence(QStringLiteral("Ctrl+-")), &MainMenuBar::zoomOutRequested);
    makeAction(zoomMenu, tr("Сбросить"), QKeySequence(QStringLiteral("Ctrl+0")), &MainMenuBar::zoomResetRequested);

    makeAction(menu, tr("Полноэкранный режим"), QKeySequence::FullScreen, &MainMenuBar::fullScreenRequested);
}

void MainMenuBar::buildHelpMenu()
{
    QMenu *menu = addMenu(tr("Справка"));

    QAction *contents = addItem(menu, tr("Справка"), QKeySequence::HelpContents);
    connect(contents, &QAction::triggered, this, &MainMenuBar::helpRequested);

    QAction *shortcuts = addItem(menu, tr("Горячие клавиши"));
    connect(shortcuts, &QAction::triggered, this, &MainMenuBar::shortcutsRequested);

    menu->addSeparator();

    QAction *about = addItem(menu, tr("О программе"));
    connect(about, &QAction::triggered, this, &MainMenuBar::aboutRequested);
}

void MainMenuBar::showLeftPanel()
{
    m_leftPanelAction->setChecked(true);
}

void MainMenuBar::setImportEnabled(bool enabled)
{
    m_importPdfAction->setEnabled(enabled);
    m_importMidiAction->setEnabled(enabled);
}

void MainMenuBar::setExportPdfEnabled(bool enabled)
{
    m_exportPdfAction->setEnabled(enabled);
}

void MainMenuBar::setExportAnalysisEnabled(bool enabled)
{
    m_exportAnalysisAction->setEnabled(enabled);
}

void MainMenuBar::setSaveEnabled(bool enabled)
{
    m_saveAction->setEnabled(enabled);
}