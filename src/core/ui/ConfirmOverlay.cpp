#include "ConfirmOverlay.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>
#include <utility>

namespace {
constexpr int kCardWidth  = 400;
constexpr int kPadding    = 20;
constexpr int kSpacing    = 12;
constexpr int kScrimAlpha = 150;
}

ConfirmOverlay::ConfirmOverlay(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_NoMousePropagation);

    m_card = new QFrame(this);
    m_card->setObjectName(QStringLiteral("confirmCard"));
    m_card->setFixedWidth(kCardWidth);
    m_card->setStyleSheet(QStringLiteral(
        "QFrame#confirmCard{background-color:#1c1f26;border:1px solid #2a2e38;border-radius:14px;}"
        "QLabel{background:transparent;color:#e6e8ec;}"
        "QLabel#confirmTitle{font-size:13pt;font-weight:600;}"
        "QLabel#confirmMessage{color:#8b93a1;}"
        "QPushButton{background-color:transparent;color:#8b93a1;border:1px solid #2a2e38;"
        "border-radius:8px;padding:8px 18px;font-size:10pt;}"
        "QPushButton:hover{background-color:#252a33;color:#e6e8ec;}"
        "QPushButton[primary=\"true\"]{background-color:#6c8cff;color:#0f1115;border:none;font-weight:600;}"
        "QPushButton[primary=\"true\"]:hover{background-color:#839eff;}"));

    auto *layout = new QVBoxLayout(m_card);
    layout->setContentsMargins(kPadding, kPadding, kPadding, kPadding);
    layout->setSpacing(kSpacing);

    m_title = new QLabel(m_card);
    m_title->setObjectName(QStringLiteral("confirmTitle"));
    m_message = new QLabel(m_card);
    m_message->setObjectName(QStringLiteral("confirmMessage"));
    m_message->setWordWrap(true);

    m_saveButton = new QPushButton(tr("Сохранить"), m_card);
    m_saveButton->setProperty("primary", true);
    auto *discardButton = new QPushButton(tr("Не сохранять"), m_card);
    auto *cancelButton = new QPushButton(tr("Отмена"), m_card);
    for(QPushButton *button : {m_saveButton, discardButton, cancelButton})
        button->setCursor(Qt::PointingHandCursor);

    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(8);
    buttons->addStretch();
    buttons->addWidget(discardButton);
    buttons->addWidget(cancelButton);
    buttons->addWidget(m_saveButton);

    layout->addWidget(m_title);
    layout->addWidget(m_message);
    layout->addLayout(buttons);

    connect(m_saveButton, &QPushButton::clicked, this, [this]{ choose(Save); });
    connect(discardButton, &QPushButton::clicked, this, [this]{ choose(Discard); });
    connect(cancelButton, &QPushButton::clicked, this, [this]{ choose(Cancel); });

    hide();
}

void ConfirmOverlay::open(const QString &title, const QString &message, Handler handler){
    m_handler = std::move(handler);
    m_title->setText(title);
    m_message->setText(message);
    if(parentWidget()) setGeometry(parentWidget()->rect());
    show();
    raise();
    m_card->adjustSize();
    m_card->move((width() - m_card->width()) / 2, (height() - m_card->height()) / 2);
    m_saveButton->setFocus();
}

void ConfirmOverlay::choose(Choice choice){
    Handler handler = std::move(m_handler);
    m_handler = nullptr;
    hide();
    if(handler) handler(choice);
}

void ConfirmOverlay::resizeEvent(QResizeEvent *event){
    QWidget::resizeEvent(event);
    m_card->move((width() - m_card->width()) / 2, (height() - m_card->height()) / 2);
}

void ConfirmOverlay::paintEvent(QPaintEvent *){
    QPainter p(this);
    p.fillRect(rect(), QColor(0, 0, 0, kScrimAlpha));
}

void ConfirmOverlay::mousePressEvent(QMouseEvent *event){
    event->accept();
}

void ConfirmOverlay::keyPressEvent(QKeyEvent *event){
    if(event->key() == Qt::Key_Escape){
        choose(Cancel);
        return;
    }
    QWidget::keyPressEvent(event);
}
