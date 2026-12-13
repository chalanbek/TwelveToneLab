#include "MainMenuBar.h"

#include <QAction>
#include <QActionGroup>
#include <QKeySequence>
#include <QMenu>
#include <QStringList>

namespace {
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

    makeAction(menu, tr("Новый"), QKeySequence::New, &MainMenuBar::newRequested);
    makeAction(menu, tr("Открыть…"), QKeySequence::Open, &MainMenuBar::openRequested);

    QMenu *recentMenu = menu->addMenu(tr("Недавние файлы"));
    addItem(recentMenu, tr("Нет недавних файлов"))->setEnabled(false);
    menu->addSeparator();

    m_saveAction = makeAction(menu, tr("Сохранить"), QKeySequence::Save, &MainMenuBar::saveRequested);
    makeAction(menu, tr("Сохранить как…"), QKeySequence::SaveAs, &MainMenuBar::saveAsRequested);

    QMenu *exportMenu = menu->addMenu(tr("Экспорт"));
    addItem(exportMenu, tr("Результаты (CSV)"));
    addItem(exportMenu, tr("Результаты (PDF)"));
    addItem(exportMenu, tr("Изображение матрицы (PNG)"));
    menu->addSeparator();

    makeAction(menu, tr("Закрыть вкладку"), QKeySequence::Close, &MainMenuBar::closeTabRequested);
    makeAction(menu, tr("Выход"), QKeySequence::Quit, &MainMenuBar::exitRequested);
}

void MainMenuBar::buildEditMenu()
{
    QMenu *menu = addMenu(tr("Правка"));

    addItem(menu, tr("Отменить"), QKeySequence::Undo);
    addItem(menu, tr("Повторить"), QKeySequence::Redo);
    menu->addSeparator();

    QMenu *copyMenu = menu->addMenu(tr("Копировать"));
    addItem(copyMenu, tr("Нормальная форма"));
    addItem(copyMenu, tr("Простая форма"));
    addItem(copyMenu, tr("Номер Форте"));
    addItem(copyMenu, tr("Вектор интервалов"));

    addItem(menu, tr("Вставить ряд"), QKeySequence::Paste);
    menu->addSeparator();

    addItem(menu, tr("Очистить ряд"));
    makeAction(menu, tr("Настройки…"), QKeySequence(QStringLiteral("Ctrl+,")), &MainMenuBar::settingsRequested);
}

void MainMenuBar::buildSetMenu()
{
    QMenu *menu = addMenu(tr("Ряд"));

    addItem(menu, tr("Применить ввод"));

    QMenu *transposeMenu = menu->addMenu(tr("Транспонировать"));
    addItem(transposeMenu, tr("Вверх на 1 полутон"), QKeySequence(QStringLiteral("Ctrl+Up")));
    addItem(transposeMenu, tr("Вниз на 1 полутон"), QKeySequence(QStringLiteral("Ctrl+Down")));
    addItem(transposeMenu, tr("На произвольный интервал…"));

    addItem(menu, tr("Инвертировать"));
    menu->addSeparator();

    addItem(menu, tr("Найти по номеру Форте…"), QKeySequence::Find);

    const QStringList sizeNames {
        tr("Трихорд"), tr("Тетрахорд"), tr("Пентахорд"), tr("Гексахорд"),
        tr("Гептахорд"), tr("Октахорд"), tr("Нонахорд")
    };

    QMenu *subsetsMenu = menu->addMenu(tr("Подмножества"));
    for(const QString &name : sizeNames) addItem(subsetsMenu, name);

    QMenu *supsetsMenu = menu->addMenu(tr("Надмножества"));
    for(const QString &name : sizeNames) addItem(supsetsMenu, name);

    QMenu *matrixMenu = menu->addMenu(tr("Матрица"));
    QActionGroup *matrixGroup = new QActionGroup(this);
    matrixGroup->setExclusive(true);
    const QStringList matrixNames {
        tr("Матрица транспонирования"),
        tr("Матрица инверсии"),
        tr("Транспонирование с инверсией по y"),
        tr("Инверсия с инверсией по y")
    };
    for(const QString &name : matrixNames){
        QAction *action = addCheckItem(matrixMenu, name);
        matrixGroup->addAction(action);
    }
    menu->addSeparator();

    addItem(menu, tr("Записать результат"), QKeySequence(QStringLiteral("Ctrl+R")));
}

void MainMenuBar::buildViewMenu()
{
    QMenu *menu = addMenu(tr("Вид"));

    addCheckItem(menu, tr("Левая панель"))->setChecked(true);
    addCheckItem(menu, tr("Правая панель"))->setChecked(true);
    addCheckItem(menu, tr("Панель результатов"))->setChecked(true);
    menu->addSeparator();

    QMenu *zoomMenu = menu->addMenu(tr("Масштаб"));
    addItem(zoomMenu, tr("Увеличить"), QKeySequence(QStringLiteral("Ctrl+=")));
    addItem(zoomMenu, tr("Уменьшить"), QKeySequence(QStringLiteral("Ctrl+-")));
    addItem(zoomMenu, tr("Сбросить"), QKeySequence(QStringLiteral("Ctrl+0")));

    addItem(menu, tr("Полноэкранный режим"), QKeySequence::FullScreen);
}

void MainMenuBar::buildHelpMenu()
{
    QMenu *menu = addMenu(tr("Справка"));

    addItem(menu, tr("Справка"), QKeySequence::HelpContents);
    addItem(menu, tr("Горячие клавиши"));
    menu->addSeparator();
    addItem(menu, tr("О программе"));
}

void MainMenuBar::setSaveEnabled(bool enabled)
{
    m_saveAction->setEnabled(enabled);
}