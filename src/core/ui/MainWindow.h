#pragma once

#include <QMainWindow>
#include <QString>
#include <functional>
#include <vector>

class Ui_MainWindow;
class MainMenuBar;
class HelpOverlay;
class ZoomView;
class InputOverlay;
class ConfirmOverlay;
class SettingsOverlay;
class HomePage;
class PCCalcWidget;
class DocumentWorkspace;
class QResizeEvent;
class QKeyEvent;
class QCloseEvent;
class QEvent;
class QTimer;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void resizeEvent(QResizeEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    int  addFileTab(const QString &title, const QString &path = QString());
    void closeFileTab(int index);

    void removeFileTab(DocumentWorkspace *workspace);
    void showCloseButtonOnly(int index);
    void switchTab(int step);
    void updateTabTitle(DocumentWorkspace *workspace);
    bool saveWorkspace(DocumentWorkspace *workspace);
    bool saveWorkspaceAs(DocumentWorkspace *workspace);
    bool writeWorkspace(DocumentWorkspace *workspace, const QString &path);
    void resolveUnsaved(std::vector<DocumentWorkspace *> pending, std::function<void()> onResolved);
    std::vector<DocumentWorkspace *> workspaces() const;

    void newFile();
    bool activateFile(const QString &path);
    void openFileAt(const QString &path);
    void updateHomeVisibility();
    void openFile();
    void saveCurrentFile();
    void saveCurrentFileAs();
    void importPdf();
    void importMidi();
    void exportPdf();
    void exportAnalysis();

    void showSettings();
    void applySettings();
    void autosave();
    void saveZoomLevel();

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
    HomePage      *m_homePage = nullptr;
    ZoomView      *m_zoomView = nullptr;
    InputOverlay  *m_inputOverlay = nullptr;
    ConfirmOverlay *m_confirmOverlay = nullptr;
    SettingsOverlay *m_settingsOverlay = nullptr;
    QTimer        *m_autosaveTimer = nullptr;
    bool           m_closeConfirmed = false;
    bool           m_leftPanelVisible = true;
    bool           m_rightPanelVisible = true;
    bool           m_resultsPanelVisible = true;
};
