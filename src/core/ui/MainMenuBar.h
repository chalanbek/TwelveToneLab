#pragma once

#include <QList>
#include <QMenuBar>

class QAction;
class QMenu;

class MainMenuBar : public QMenuBar {
    Q_OBJECT
public:
    explicit MainMenuBar(QWidget *parent = nullptr);

    QString shortcutsHtml() const;
    void setMatrixType(int type);
    void showLeftPanel();

public slots:
    void setSaveEnabled(bool enabled);
    void setImportEnabled(bool enabled);
    void setExportPdfEnabled(bool enabled);
    void setExportAnalysisEnabled(bool enabled);

signals:
    void newRequested();
    void openRequested();
    void recentRequested(const QString &path);
    void saveRequested();
    void saveAsRequested();
    void exportPdfRequested();
    void exportAnalysisRequested();
    void fileMenuAboutToShow();
    void importPdfRequested();
    void importMidiRequested();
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
    void rowMenuAboutToShow();
    void applyInputRequested();
    void transposeRequested(int steps);
    void transposeByIntervalRequested();
    void invertRequested();
    void forteSearchRequested();
    void subsetsRequested(int size);
    void supsetsRequested(int size);
    void matrixRequested(int type);
    void recordRequested();
    void undoRequested();
    void redoRequested();
    void copyRequested(int field);
    void pasteRequested();
    void clearSetRequested();

private:
    void buildFileMenu();
    void buildEditMenu();
    void buildSetMenu();
    void buildViewMenu();
    void buildHelpMenu();
    void rebuildRecentMenu();

    QAction *makeAction(QMenu *menu,
                        const QString &text,
                        const QKeySequence &shortcut,
                        void (MainMenuBar::*signal)());

    QMenu *m_recentMenu = nullptr;
    QAction *m_saveAction = nullptr;
    QAction *m_importPdfAction = nullptr;
    QAction *m_importMidiAction = nullptr;
    QAction *m_exportPdfAction = nullptr;
    QAction *m_exportAnalysisAction = nullptr;
    QAction *m_leftPanelAction = nullptr;
    QList<QAction *> m_matrixActions;
};