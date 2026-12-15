#pragma once

#include <QMainWindow>
#include <QString>

class Ui_MainWindow;
class MainMenuBar;
class HelpOverlay;
class ZoomView;
class InputOverlay;
class PCCalcWidget;
class DocumentWorkspace;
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

    void setLeftPanelVisible(bool visible);
    void setRightPanelVisible(bool visible);
    void setResultsPanelVisible(bool visible);
    void applyPanelVisibility(DocumentWorkspace *workspace);
    void applyPanelVisibilityToAll();
    void toggleFullScreen();
    void connectSetMenu();
    void connectEditMenu();
    DocumentWorkspace *currentWorkspace() const;
    PCCalcWidget *currentCalcWidget() const;
    void askTransposition();
    void askForteNumber();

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
    ZoomView      *m_zoomView = nullptr;
    InputOverlay  *m_inputOverlay = nullptr;
    bool           m_leftPanelVisible = true;
    bool           m_rightPanelVisible = true;
    bool           m_resultsPanelVisible = true;
};