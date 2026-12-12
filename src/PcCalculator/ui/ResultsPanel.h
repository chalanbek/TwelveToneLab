#pragma once
#include <QWidget>
#include <vector>
#include "../PCResult.h"

class QFrame;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QVBoxLayout;

class ResultsPanel : public QWidget {
    Q_OBJECT
public:
    explicit ResultsPanel(QWidget *parent = nullptr);

    void addResult(const PCResult &result);

signals:
    void deleteRequested(int index);
    void editRequested(int index);
    void moveRequested(int from, int to);

protected:
    void paintEvent(QPaintEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    int cardIndex(const QWidget *card) const;
    int centerY(const QFrame *card) const;
    void removeResult(int index);
    void startDrag(QFrame *card);
    void updateDrag(QFrame *card, int cursorY);
    void finishPress(QFrame *card);
    void moveCard(int from, int to);

    QVBoxLayout *m_cardsLayout = nullptr;
    std::vector<QFrame *> m_cards;
    QFrame *m_pressedCard = nullptr;
    QPoint m_pressGlobal;
    bool m_dragging = false;
    int m_dragOrigin = -1;
};

class ResultDescriptionEditor : public QWidget {
    Q_OBJECT
public:
    explicit ResultDescriptionEditor(QWidget *parent = nullptr);

    void open(int index, const PCString &description);

signals:
    void saved(int index, const PCString &description);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    QFrame *m_card = nullptr;
    QPlainTextEdit *m_edit = nullptr;
    QPushButton *m_cancelButton = nullptr;
    QPushButton *m_saveButton = nullptr;
    int m_index = -1;
};