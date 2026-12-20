#pragma once
#include <QWidget>

class QCheckBox;
class QComboBox;
class QFrame;
class QPushButton;

class SettingsOverlay : public QWidget {
    Q_OBJECT
public:
    explicit SettingsOverlay(QWidget *parent = nullptr);

    void open();

signals:
    void changed();

protected:
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void load();
    void store();
    void reset();

    QFrame *m_card = nullptr;
    QComboBox *m_zoom = nullptr;
    QComboBox *m_recent = nullptr;
    QCheckBox *m_autosave = nullptr;
    QComboBox *m_autosaveMinutes = nullptr;
    QComboBox *m_history = nullptr;
    QComboBox *m_matrix = nullptr;
    QCheckBox *m_expand = nullptr;
    QComboBox *m_pageSize = nullptr;
    QCheckBox *m_footer = nullptr;
    QPushButton *m_closeButton = nullptr;
    bool m_loading = false;
};
