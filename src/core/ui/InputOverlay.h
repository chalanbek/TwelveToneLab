#pragma once
#include <QWidget>
#include <functional>

class QFrame;
class QLabel;
class QLineEdit;

class InputOverlay : public QWidget {
public:
    using Handler = std::function<bool(const QString &)>;

    explicit InputOverlay(QWidget *parent = nullptr);

    void open(const QString &title, const QString &placeholder, const QString &errorText, Handler handler);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void submit();

    QFrame *m_card = nullptr;
    QLabel *m_title = nullptr;
    QLineEdit *m_edit = nullptr;
    QLabel *m_error = nullptr;
    Handler m_handler;
};
