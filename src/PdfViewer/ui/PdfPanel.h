#pragma once
#include <QWidget>
#include <functional>
#include "PdfAnnotation.h"

class PdfPageView;
class PdfToolBar;
class QTimer;
class QLabel;
class QPushButton;

class PdfPanel : public QWidget {
    Q_OBJECT
public:
    explicit PdfPanel(QWidget *parent = nullptr);

    void setState(const PdfState &state, const PdfStyle &style);
    bool handleKey(int key);
    void showOpenError(const QString &path);
    void setShortcutsVisible(bool visible);
    void setTextProvider(std::function<QString(PdfTool)> provider);

signals:
    void closeRequested();
    void fileDropped(const QString &path);
    void annotationCreated(const PdfAnnotation &annotation);
    void styleRequested(const PdfStyle &style);

private:
    void updateControls();
    void showHint(const QString &text);

    PCBytesPtr m_data;
    PdfPageView *m_view = nullptr;
    PdfToolBar *m_toolBar = nullptr;
    QLabel *m_hintLabel = nullptr;
    QTimer *m_hintTimer = nullptr;
    QLabel *m_nameLabel = nullptr;
    QLabel *m_pageLabel = nullptr;
    QPushButton *m_zoomOutButton = nullptr;
    QPushButton *m_zoomResetButton = nullptr;
    QPushButton *m_zoomInButton = nullptr;
    QPushButton *m_closeButton = nullptr;
};
