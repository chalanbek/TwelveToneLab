#pragma once

#include <QMenuBar>

class QAction;
class QMenu;

class MainMenuBar : public QMenuBar {
    Q_OBJECT
public:
    explicit MainMenuBar(QWidget *parent = nullptr);

    QString shortcutsHtml() const;

public slots:
    void setSaveEnabled(bool enabled);

signals:
    void newRequested();
    void openRequested();
    void saveRequested();
    void saveAsRequested();
    void exportRequested();
    void closeTabRequested();
    void settingsRequested();
    void exitRequested();
    void helpRequested();
    void shortcutsRequested();
    void aboutRequested();
    void leftPanelToggled(bool visible);
    void rightPanelToggled(bool visible);
    void resultsPanelToggled(bool visible);
    void zoomInRequested();
    void zoomOutRequested();
    void zoomResetRequested();
    void fullScreenRequested();

private:
    void buildFileMenu();
    void buildEditMenu();
    void buildSetMenu();
    void buildViewMenu();
    void buildHelpMenu();

    QAction *makeAction(QMenu *menu,
                        const QString &text,
                        const QKeySequence &shortcut,
                        void (MainMenuBar::*signal)());

    QAction *m_saveAction = nullptr;
};