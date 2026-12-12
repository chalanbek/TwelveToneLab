#include "MainMenuBar.h"

#include <QAction>
#include <QKeySequence>
#include <QMenu>

MainMenuBar::MainMenuBar(QWidget *parent)
    : QMenuBar(parent)
{
    buildFileMenu();
    buildEditMenu();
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

    makeAction(menu, tr("Новый"),    QKeySequence::New,  &MainMenuBar::newRequested);
    makeAction(menu, tr("Открыть…"), QKeySequence::Open, &MainMenuBar::openRequested);
    menu->addSeparator();

    m_saveAction = makeAction(menu, tr("Сохранить"),      QKeySequence::Save,   &MainMenuBar::saveRequested);
    makeAction(menu, tr("Сохранить как…"), QKeySequence::SaveAs, &MainMenuBar::saveAsRequested);
    makeAction(menu, tr("Экспорт…"),       QKeySequence(QStringLiteral("Ctrl+E")), &MainMenuBar::exportRequested);
    menu->addSeparator();

    makeAction(menu, tr("Закрыть вкладку"), QKeySequence::Close, &MainMenuBar::closeTabRequested);
    makeAction(menu, tr("Настройки…"),      QKeySequence(QStringLiteral("Ctrl+,")), &MainMenuBar::settingsRequested);
    menu->addSeparator();

    makeAction(menu, tr("Выход"), QKeySequence::Quit, &MainMenuBar::exitRequested);
}

void MainMenuBar::buildEditMenu() { addMenu(tr("Правка")); }
void MainMenuBar::buildViewMenu() { addMenu(tr("Вид")); }
void MainMenuBar::buildHelpMenu() { addMenu(tr("Справка")); }

void MainMenuBar::setSaveEnabled(bool enabled)
{
    m_saveAction->setEnabled(enabled);
}