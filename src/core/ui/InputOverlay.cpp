#include "InputOverlay.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
constexpr int kCardWidth  = 360;
constexpr int kPadding    = 20;
constexpr int kSpacing    = 12;
constexpr int kScrimAlpha = 150;
}

InputOverlay::InputOverlay(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_NoMousePropagation);

    m_card = new QFrame(this);
    m_card->setObjectName(QStringLiteral("inputCard"));
    m_card->setFixedWidth(kCardWidth);
    m_card->setStyleSheet(QStringLiteral(
        "QFrame#inputCard{background-color:#1c1f26;border:1px solid #2a2e38;border-radius:14px;}"
        "QLabel{background:transparent;color:#e6e8ec;}"
        "QLabel#inputTitle{font-size:13pt;font-weight:600;}"
        "QLabel#inputError{color:#ff7b7b;}"
        "QLineEdit{background-color:#14161b;color:#e6e8ec;border:1px solid #2a2e38;"
        "border-radius:8px;padding:8px 10px;"
        "selection-background-color:#6c8cff;selection-color:#0f1115;}"
        "QLineEdit:focus{border:1px solid #6c8cff;}"
        "QPushButton{background-color:transparent;color:#8b93a1;border:1px solid #2a2e38;"
        "border-radius:8px;padding:8px 18px;font-size:10pt;}"
        "QPushButton:hover{background-color:#252a33;color:#e6e8ec;}"
        "QPushButton[primary=\"true\"]{background-color:#6c8cff;color:#0f1115;border:none;font-weight:600;}"
        "QPushButton[primary=\"true\"]:hover{background-color:#839eff;}"));

    auto *layout = new QVBoxLayout(m_card);
    layout->setContentsMargins(kPadding, kPadding, kPadding, kPadding);
    layout->setSpacing(kSpacing);

    m_title = new QLabel(m_card);
    m_title->setObjectName(QStringLiteral("inputTitle"));
    m_edit = new QLineEdit(m_card);
    m_error = new QLabel(m_card);
    m_error->setObjectName(QStringLiteral("inputError"));
    m_error->setWordWrap(true);

    auto *cancelButton = new QPushButton(tr("Отмена"), m_card);
    auto *applyButton = new QPushButton(tr("Применить"), m_card);
    applyButton->setProperty("primary", true);
    cancelButton->setCursor(Qt::PointingHandCursor);
    applyButton->setCursor(Qt::PointingHandCursor);

    auto *buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(cancelButton);
    buttons->addWidget(applyButton);

    layout->addWidget(m_title);
    layout->addWidget(m_edit);
    layout->addWidget(m_error);
    layout->addLayout(buttons);

    connect(cancelButton, &QPushButton::clicked, this, [this]{ hide(); });
    connect(applyButton, &QPushButton::clicked, this, [this]{ submit(); });
    connect(m_edit, &QLineEdit::returnPressed, this, [this]{ submit(); });

    hide();
}

void InputOverlay::open(const QString &title, const QString &placeholder, const QString &errorText, Handler handler){
    m_handler = std::move(handler);
    m_title->setText(title);
    m_edit->setPlaceholderText(placeholder);
    m_edit->clear();
    m_error->setText(errorText);
    m_error->hide();
    if(parentWidget()) setGeometry(parentWidget()->rect());
    show();
    raise();
    m_card->adjustSize();
    m_card->move((width() - m_card->width()) / 2, (height() - m_card->height()) / 2);
    m_edit->setFocus();
}

void InputOverlay::submit(){
    if(m_handler && m_handler(m_edit->text().trimmed())){
        hide();
        return;
    }
    m_error->show();
    m_card->adjustSize();
    m_edit->selectAll();
    m_edit->setFocus();
}

void InputOverlay::resizeEvent(QResizeEvent *event){
    QWidget::resizeEvent(event);
    m_card->move((width() - m_card->width()) / 2, (height() - m_card->height()) / 2);
}

void InputOverlay::paintEvent(QPaintEvent *){
    QPainter p(this);
    p.fillRect(rect(), QColor(0, 0, 0, kScrimAlpha));
}

void InputOverlay::mousePressEvent(QMouseEvent *event){
    if(!m_card->geometry().contains(event->position().toPoint())) hide();
    event->accept();
}

void InputOverlay::keyPressEvent(QKeyEvent *event){
    if(event->key() == Qt::Key_Escape){
        hide();
        return;
    }
    QWidget::keyPressEvent(event);
}
