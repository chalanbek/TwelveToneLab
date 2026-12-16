#pragma once
#include <QWidget>

class PdfPageView;
class QLabel;
class QPushButton;

class PdfPanel : public QWidget {
    Q_OBJECT
public:
    explicit PdfPanel(QWidget *parent = nullptr);

    bool load(const QString &path);

private:
    void unload();
    void updateControls();

    PdfPageView *m_view = nullptr;
    QLabel *m_nameLabel = nullptr;
    QLabel *m_pageLabel = nullptr;
    QPushButton *m_zoomOutButton = nullptr;
    QPushButton *m_zoomResetButton = nullptr;
    QPushButton *m_zoomInButton = nullptr;
    QPushButton *m_closeButton = nullptr;
};
