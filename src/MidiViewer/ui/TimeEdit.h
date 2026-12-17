#pragma once
#include <QWidget>
#include <array>

class QLabel;
class QLineEdit;

class TimeEdit : public QWidget {
    Q_OBJECT
public:
    explicit TimeEdit(QWidget *parent = nullptr);

    double seconds() const;
    void setSeconds(double seconds);
    void setHoursVisible(bool visible);
    void focusFirst();

signals:
    void edited();
    void completed();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    static constexpr int kCount = 4;

    int indexOf(const QObject *field) const;
    bool focusField(int index);
    void handleTyping(int index, const QString &text);
    void normalize(int index);
    void step(int index, int delta);
    void showValue();
    void finish();

    std::array<QLineEdit *, kCount> m_fields{};
    std::array<QLabel *, kCount> m_units{};
    double m_seconds = 0.0;
    bool m_dirty = false;
};
