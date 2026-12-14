#pragma once

#include <QMainWindow>
#include <QString>

class Ui_MainWindow;
class MainMenuBar;
class HelpOverlay;
class QResizeEvent;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    int  addFileTab(const QString &title, const QString &path = QString());
    void closeFileTab(int index);

    void newFile();
    void openFile();
    void saveCurrentFile();
    void saveCurrentFileAs();

    void showHelp();
    void showShortcuts();
    void showAbout();
    void renderHelp();

    Ui_MainWindow *ui;
    MainMenuBar   *m_menuBar = nullptr;
    HelpOverlay   *m_helpOverlay = nullptr;
    QString        m_helpMarkdown;
    int            m_helpFilterIndex = 0;
    int m_untitledCounter = 0;
};