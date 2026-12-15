#pragma once
#include <QWidget>
#include <functional>

class QFrame;
class QLabel;
class QPushButton;

class ConfirmOverlay : public QWidget {
public:
    enum Choice { Save, Discard, Cancel };
    using Handler = std::function<void(Choice)>;

    explicit ConfirmOverlay(QWidget *parent = nullptr);

    void open(const QString &title, const QString &message, Handler handler);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void choose(Choice choice);

    QFrame *m_card = nullptr;
    QLabel *m_title = nullptr;
    QLabel *m_message = nullptr;
    QPushButton *m_saveButton = nullptr;
    Handler m_handler;
};
