#pragma once

#include <QMainWindow>
#include <QString>

class Ui_MainWindow;
class MainMenuBar;

// Поля m_pcCalcBlock и m_context удалены: панели и контекст
// теперь принадлежат DocumentWorkspace (по одному на каждый открытый файл).
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    int  addFileTab(const QString &title, const QString &path = QString());
    void closeFileTab(int index);

    void newFile();
    void openFile();
    void saveCurrentFile();
    void saveCurrentFileAs();

    Ui_MainWindow *ui;
    MainMenuBar   *m_menuBar = nullptr;
    // Счётчик для названий новых файлов ("Без названия N").
    int m_untitledCounter = 0;
};
