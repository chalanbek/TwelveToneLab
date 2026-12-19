#pragma once
#include <QWidget>

class QLabel;
class QPushButton;
class QVBoxLayout;
class QVariantAnimation;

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
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    QWidget *buildLeftColumn(QWidget *parent);
    QWidget *buildRecentPanel(QWidget *parent);
    QWidget *buildEmptyState(QWidget *parent);
    void showTip(int index);

    QWidget *m_recentContainer = nullptr;
    QVBoxLayout *m_recentLayout = nullptr;
    QPushButton *m_clearButton = nullptr;
    QLabel *m_tipLabel = nullptr;
    int m_tipIndex = 0;
    QVariantAnimation *m_rotation = nullptr;
    qreal m_angle = 0.0;
};
