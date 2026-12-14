#pragma once

#include <QString>
#include <QStringList>
#include <QWidget>

class QComboBox;
class QFrame;
class QKeyEvent;
class QLabel;
class QMouseEvent;
class QPaintEvent;
class QPushButton;
class QResizeEvent;
class QTextBrowser;

class HelpOverlay : public QWidget {
    Q_OBJECT
public:
    explicit HelpOverlay(QWidget *parent = nullptr);

    void setFilterItems(const QStringList &items);
    void showMarkdown(const QString &title, const QString &markdown,
                      const QString &html = QString(), bool withFilter = false);
    void showHtml(const QString &title, const QString &html);

signals:
    void filterChanged(int index);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void present();

    QFrame *m_card = nullptr;
    QLabel *m_title = nullptr;
    QComboBox *m_filter = nullptr;
    QTextBrowser *m_browser = nullptr;
    QPushButton *m_closeButton = nullptr;
};