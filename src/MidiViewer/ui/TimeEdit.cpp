#include "TimeEdit.h"
#include "MidiViewer/MidiTime.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QTimer>
#include <algorithm>

namespace {
constexpr int kDigits[]  = {2, 2, 2, 3};
constexpr int kMaximum[] = {99, 59, 59, 999};
constexpr int kWidths[]  = {34, 34, 34, 44};
}

TimeEdit::TimeEdit(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(3);

    const QString units[] = {tr("ч"), tr("м"), tr("с"), tr("мс")};
    const QString tips[] = {tr("Часы"), tr("Минуты"), tr("Секунды"), tr("Миллисекунды")};
    for(int i = 0; i < kCount; ++i){
        auto *field = new QLineEdit(this);
        field->setMaxLength(kDigits[i]);
        field->setFixedWidth(kWidths[i]);
        field->setAlignment(Qt::AlignCenter);
        field->setToolTip(tips[i]);
        field->setStyleSheet(QStringLiteral("padding: 5px 2px;"));
        field->setValidator(new QRegularExpressionValidator(
            QRegularExpression(QStringLiteral("[0-9]*")), field));
        field->installEventFilter(this);
        m_fields[static_cast<std::size_t>(i)] = field;

        auto *unit = new QLabel(units[i], this);
        unit->setObjectName(QStringLiteral("midiMuted"));
        m_units[static_cast<std::size_t>(i)] = unit;

        layout->addWidget(field);
        layout->addWidget(unit);

        connect(field, &QLineEdit::textEdited, this, [this, i](const QString &text){ handleTyping(i, text); });
        connect(field, &QLineEdit::returnPressed, this, [this, i]{
            normalize(i);
            finish();
            m_fields[static_cast<std::size_t>(i)]->selectAll();
        });
    }
    showValue();
}

double TimeEdit::seconds() const{
    return m_seconds;
}

void TimeEdit::setSeconds(double seconds){
    m_seconds = seconds;
    m_dirty = false;
    showValue();
}

void TimeEdit::setHoursVisible(bool visible){
    m_fields[0]->setVisible(visible);
    m_units[0]->setVisible(visible);
}

void TimeEdit::focusFirst(){
    focusField(m_fields[0]->isHidden() ? 1 : 0);
}

bool TimeEdit::eventFilter(QObject *watched, QEvent *event){
    const int index = indexOf(watched);
    if(index < 0) return QWidget::eventFilter(watched, event);
    QLineEdit *field = m_fields[static_cast<std::size_t>(index)];

    if(event->type() == QEvent::ShortcutOverride){
        const auto *key = static_cast<QKeyEvent *>(event);
        if(key->matches(QKeySequence::Undo) || key->matches(QKeySequence::Redo)){
            event->ignore();
            return true;
        }
    }
    else if(event->type() == QEvent::FocusIn){
        QTimer::singleShot(0, field, &QLineEdit::selectAll);
    }
    else if(event->type() == QEvent::FocusOut){
        normalize(index);
        if(indexOf(QApplication::focusWidget()) < 0) finish();
    }
    else if(event->type() == QEvent::KeyPress){
        const auto *key = static_cast<QKeyEvent *>(event);
        const bool atStart = field->cursorPosition() == 0 && !field->hasSelectedText();
        const bool atEnd = field->cursorPosition() == field->text().size() && !field->hasSelectedText();
        switch(key->key()){
        case Qt::Key_Up:
            step(index, 1);
            return true;
        case Qt::Key_Down:
            step(index, -1);
            return true;
        case Qt::Key_Left:
            if(atStart && focusField(index - 1)) return true;
            break;
        case Qt::Key_Right:
            if(atEnd && focusField(index + 1)) return true;
            break;
        case Qt::Key_Backspace:
            if(field->text().isEmpty() && focusField(index - 1)) return true;
            break;
        case Qt::Key_Colon:
        case Qt::Key_Period:
        case Qt::Key_Comma:
        case Qt::Key_Space:
            focusField(index + 1);
            return true;
        default:
            break;
        }
    }
    return QWidget::eventFilter(watched, event);
}

int TimeEdit::indexOf(const QObject *field) const{
    const auto it = std::find(m_fields.begin(), m_fields.end(), field);
    return it == m_fields.end() ? -1 : static_cast<int>(it - m_fields.begin());
}

bool TimeEdit::focusField(int index){
    if(index < 0 || index >= kCount) return false;
    QLineEdit *field = m_fields[static_cast<std::size_t>(index)];
    if(field->isHidden()) return false;
    field->setFocus(Qt::TabFocusReason);
    field->selectAll();
    return true;
}

void TimeEdit::handleTyping(int index, const QString &text){
    m_dirty = true;
    const bool full = text.size() == kDigits[index];
    const bool overflow = !text.isEmpty() && text.toInt() * 10 > kMaximum[index];
    if(!full && !overflow) return;

    normalize(index);
    if(focusField(index + 1)) return;
    finish();
    emit completed();
}

void TimeEdit::normalize(int index){
    QLineEdit *field = m_fields[static_cast<std::size_t>(index)];
    const int value = std::min(field->text().toInt(), kMaximum[index]);
    field->setText(QStringLiteral("%1").arg(value, kDigits[index], 10, QLatin1Char('0')));
}

void TimeEdit::step(int index, int delta){
    QLineEdit *field = m_fields[static_cast<std::size_t>(index)];
    const int range = kMaximum[index] + 1;
    field->setText(QString::number((field->text().toInt() + delta + range) % range));
    normalize(index);
    field->selectAll();
    m_dirty = true;
}

void TimeEdit::showValue(){
    const MidiTime::Parts parts = MidiTime::split(m_seconds);
    const int values[] = {parts.hours, parts.minutes, parts.seconds, parts.milliseconds};
    for(int i = 0; i < kCount; ++i)
        m_fields[static_cast<std::size_t>(i)]->setText(
            QStringLiteral("%1").arg(values[i], kDigits[i], 10, QLatin1Char('0')));
}

void TimeEdit::finish(){
    if(!m_dirty) return;
    m_dirty = false;
    m_seconds = MidiTime::join({m_fields[0]->text().toInt(), m_fields[1]->text().toInt(),
                                m_fields[2]->text().toInt(), m_fields[3]->text().toInt()});
    emit edited();
}
