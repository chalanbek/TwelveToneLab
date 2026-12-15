#pragma once
#include <QWidget>

class QPushButton;
class QVBoxLayout;

class HomePage : public QWidget {
    Q_OBJECT
public:
    explicit HomePage(QWidget *parent = nullptr);

    void refreshRecent();

signals:
    void newRequested();
    void openRequested();
    void recentRequested(const QString &path);
    void helpRequested();
    void shortcutsRequested();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QWidget *buildLeftColumn(QWidget *parent);
    QWidget *buildRecentPanel(QWidget *parent);
    QWidget *buildEmptyState(QWidget *parent);

    QWidget *m_recentContainer = nullptr;
    QVBoxLayout *m_recentLayout = nullptr;
    QPushButton *m_clearButton = nullptr;
};
