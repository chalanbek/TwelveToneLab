#include "ResultsPanel.h"

#include <QApplication>
#include <QEvent>
#include <QFont>
#include <QFontMetrics>
#include <QFrame>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSizePolicy>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>

namespace {
constexpr int  kPanelMargin       = 8;
constexpr int  kCardMargin        = 14;
constexpr int  kCardPaddingV      = 10;
constexpr int  kCardBorder        = 1;
constexpr int  kCardSpacing       = 10;
constexpr int  kCardFontPt        = 11;
constexpr int  kDetailFontPt      = 9;
constexpr int  kInfoSpacing       = 2;
constexpr int  kDetailSpacing     = 8;
constexpr int  kActionSize        = 20;
constexpr int  kActionSpacing     = 4;
constexpr int  kActionsGap        = 8;
constexpr int  kPanelRadius       = 12;
constexpr int  kShadowSteps       = 8;
constexpr int  kShadowAlpha       = 110;
constexpr int  kWidthReserve      = 6;
const char    *kWidestSample      = "0 1 2 3 4 5 6 7 8";
constexpr qreal kDragOpacity      = 0.7;

constexpr int  kEditorWidth       = 460;
constexpr int  kEditorHeight      = 300;
constexpr int  kEditorPadding     = 20;
constexpr int  kEditorSpacing     = 12;
constexpr int  kEditorRadius      = 14;
constexpr int  kEditorButtonGap   = 8;
constexpr int  kScrimAlpha        = 150;

QFont cardFont(const QFont &base, int pointSize = kCardFontPt){
    QFont f(base);
    f.setPointSize(pointSize);
    return f;
}
}

ResultsPanel::ResultsPanel(QWidget *parent)
    : QWidget(parent)
{
    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setStyleSheet(QStringLiteral("QScrollArea{background:transparent;}"));
    scroll->viewport()->setAutoFillBackground(false);

    auto *container = new QWidget;
    container->setObjectName(QStringLiteral("resultsContainer"));
    container->setStyleSheet(QStringLiteral("QWidget#resultsContainer{background:transparent;}"));

    m_cardsLayout = new QVBoxLayout(container);
    m_cardsLayout->setContentsMargins(0, 0, 0, 0);
    m_cardsLayout->setSpacing(kCardSpacing);
    m_cardsLayout->addStretch();

    scroll->setWidget(container);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(kPanelMargin, kPanelMargin, kPanelMargin, kPanelMargin);
    root->addWidget(scroll);

    const QFontMetrics fm(cardFont(font()));
    const int textWidth = fm.horizontalAdvance(QString::fromLatin1(kWidestSample));
    const int scrollbarWidth = style()->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, this);
    setFixedWidth(textWidth
                  + 2 * kCardMargin
                  + 2 * kCardBorder
                  + 2 * kPanelMargin
                  + scrollbarWidth
                  + kWidthReserve
                  + kActionsGap
                  + 2 * kActionSize
                  + kActionSpacing);
}

void ResultsPanel::addResult(const PCResult &result){
    auto *card = new QFrame;
    card->setObjectName(QStringLiteral("resultCard"));
    card->setCursor(Qt::PointingHandCursor);
    card->setStyleSheet(QStringLiteral(
        "QFrame#resultCard{"
        "background-color:#1c1f26;"
        "border:1px solid #2a2e38;"
        "border-radius:12px;}"
        "QLabel{background:transparent;color:#e6e8ec;}"
        "QLabel#forteLabel{color:#6c8cff;font-weight:600;}"
        "QLabel#detailLabel{color:#8b93a1;}"
        "QToolButton{"
        "background-color:#2a2e38;"
        "border:none;"
        "border-radius:10px;"
        "color:#8b93a1;"
        "font-size:9pt;"
        "padding:0px;}"
        "QToolButton:hover{background-color:#353b47;color:#e6e8ec;}"
        "QToolButton#deleteResultButton:hover{color:#ff7b7b;}"));

    auto makeLabel = [card](const QString &text, int pointSize, const char *name){
        auto *label = new QLabel(text, card);
        label->setObjectName(QLatin1String(name));
        label->setFont(cardFont(card->font(), pointSize));
        label->setAttribute(Qt::WA_TransparentForMouseEvents);
        return label;
    };

    auto *cardLayout = new QHBoxLayout(card);
    cardLayout->setContentsMargins(kCardMargin, kCardPaddingV, kCardMargin, kCardPaddingV);
    cardLayout->setSpacing(kActionsGap);

    auto *infoLayout = new QVBoxLayout;
    infoLayout->setContentsMargins(0, 0, 0, 0);
    infoLayout->setSpacing(kInfoSpacing);

    auto *normalFormLabel = makeLabel(QString::fromStdString(result.getNormalForm()), kCardFontPt, "normalFormLabel");
    auto *forteLabel = makeLabel(QString::fromStdString(result.getForteNumber()), kDetailFontPt, "forteLabel");
    auto *primeFormLabel = makeLabel(QString::fromStdString(result.getPrimeForm()), kDetailFontPt, "detailLabel");
    auto *vectorLabel = makeLabel(QString::fromStdString(result.getVector()), kDetailFontPt, "detailLabel");

    auto *detailLayout = new QHBoxLayout;
    detailLayout->setContentsMargins(0, 0, 0, 0);
    detailLayout->setSpacing(kDetailSpacing);
    detailLayout->addWidget(forteLabel);
    detailLayout->addStretch();
    detailLayout->addWidget(primeFormLabel);

    infoLayout->addWidget(normalFormLabel);
    infoLayout->addLayout(detailLayout);
    infoLayout->addWidget(vectorLabel);

    cardLayout->addLayout(infoLayout, 1);

    auto *actions = new QWidget(card);
    actions->setObjectName(QStringLiteral("resultActions"));
    auto *actionsLayout = new QHBoxLayout(actions);
    actionsLayout->setContentsMargins(0, 0, 0, 0);
    actionsLayout->setSpacing(kActionSpacing);

    auto *editButton = new QToolButton(actions);
    editButton->setObjectName(QStringLiteral("editResultButton"));
    editButton->setText(QStringLiteral("\u270E"));
    editButton->setToolTip(tr("Добавить описание"));

    auto *deleteButton = new QToolButton(actions);
    deleteButton->setObjectName(QStringLiteral("deleteResultButton"));
    deleteButton->setText(QStringLiteral("\u2715"));
    deleteButton->setToolTip(tr("Удалить результат"));

    for(QToolButton *button : {editButton, deleteButton}){
        button->setFixedSize(kActionSize, kActionSize);
        button->setCursor(Qt::PointingHandCursor);
        button->setFocusPolicy(Qt::NoFocus);
        actionsLayout->addWidget(button);
    }

    QSizePolicy retainPolicy = actions->sizePolicy();
    retainPolicy.setRetainSizeWhenHidden(true);
    actions->setSizePolicy(retainPolicy);
    actions->hide();
    cardLayout->addWidget(actions, 0, Qt::AlignVCenter);

    connect(editButton, &QToolButton::clicked, this, [this, card]{
        const int index = cardIndex(card);
        if(index < 0) return;
        emit editRequested(index);
    });
    connect(deleteButton, &QToolButton::clicked, this, [this, card]{
        const int index = cardIndex(card);
        if(index < 0) return;
        emit deleteRequested(index);
        removeResult(index);
    });

    card->installEventFilter(this);
    m_cardsLayout->insertWidget(m_cardsLayout->count() - 1, card);
    m_cards.push_back(card);
}

int ResultsPanel::cardIndex(const QWidget *card) const{
    const auto it = std::find(m_cards.begin(), m_cards.end(), card);
    return it == m_cards.end() ? -1 : static_cast<int>(it - m_cards.begin());
}

int ResultsPanel::centerY(const QFrame *card) const{
    return card->mapToGlobal(card->rect().center()).y();
}

void ResultsPanel::removeResult(int index){
    if(index < 0 || index >= static_cast<int>(m_cards.size())) return;
    QFrame *card = m_cards[static_cast<size_t>(index)];
    m_cards.erase(m_cards.begin() + index);
    m_cardsLayout->removeWidget(card);
    card->deleteLater();
}

void ResultsPanel::startDrag(QFrame *card){
    m_dragging = true;
    card->setCursor(Qt::ClosedHandCursor);
    auto *effect = new QGraphicsOpacityEffect(card);
    effect->setOpacity(kDragOpacity);
    card->setGraphicsEffect(effect);
}

void ResultsPanel::updateDrag(QFrame *card, int cursorY){
    const int from = cardIndex(card);
    if(from < 0) return;

    int target = 0;
    for(int j = 0; j < static_cast<int>(m_cards.size()); ++j){
        if(j == from) continue;
        if(centerY(m_cards[static_cast<size_t>(j)]) < cursorY) ++target;
    }
    if(target != from) moveCard(from, target);
}

void ResultsPanel::finishPress(QFrame *card){
    if(m_dragging){
        card->setGraphicsEffect(nullptr);
        card->setCursor(Qt::PointingHandCursor);
        const int to = cardIndex(card);
        if(m_dragOrigin >= 0 && to >= 0 && to != m_dragOrigin)
            emit moveRequested(m_dragOrigin, to);
    }
    else{
        const int index = cardIndex(card);
        if(index >= 0) emit editRequested(index);
    }
    m_pressedCard = nullptr;
    m_dragging = false;
    m_dragOrigin = -1;
}

void ResultsPanel::moveCard(int from, int to){
    QFrame *card = m_cards[static_cast<size_t>(from)];
    m_cards.erase(m_cards.begin() + from);
    m_cards.insert(m_cards.begin() + to, card);
    m_cardsLayout->removeWidget(card);
    m_cardsLayout->insertWidget(to, card);
    m_cardsLayout->activate();
}

bool ResultsPanel::eventFilter(QObject *watched, QEvent *event){
    if(auto *card = qobject_cast<QFrame *>(watched)){
        switch(event->type()){
        case QEvent::Enter:
        case QEvent::Leave:
            if(auto *actions = card->findChild<QWidget *>(QStringLiteral("resultActions")))
                actions->setVisible(event->type() == QEvent::Enter);
            break;
        case QEvent::MouseButtonPress: {
            auto *mouse = static_cast<QMouseEvent *>(event);
            if(mouse->button() != Qt::LeftButton) break;
            m_pressedCard = card;
            m_pressGlobal = mouse->globalPosition().toPoint();
            m_dragging = false;
            m_dragOrigin = cardIndex(card);
            return true;
        }
        case QEvent::MouseMove: {
            if(card != m_pressedCard) break;
            auto *mouse = static_cast<QMouseEvent *>(event);
            const QPoint global = mouse->globalPosition().toPoint();
            if(!m_dragging){
                if((global - m_pressGlobal).manhattanLength() < QApplication::startDragDistance())
                    return true;
                startDrag(card);
            }
            updateDrag(card, global.y());
            return true;
        }
        case QEvent::MouseButtonRelease: {
            if(card != m_pressedCard) break;
            auto *mouse = static_cast<QMouseEvent *>(event);
            if(mouse->button() != Qt::LeftButton) break;
            finishPress(card);
            return true;
        }
        default:
            break;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void ResultsPanel::paintEvent(QPaintEvent *){
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);

    QPainterPath path;
    path.addRoundedRect(r, kPanelRadius, kPanelRadius);
    p.fillPath(path, QColor(QStringLiteral("#14161b")));

    p.save();
    p.setClipPath(path);
    p.setBrush(Qt::NoBrush);
    for(int i = 0; i < kShadowSteps; ++i){
        const qreal t = 1.0 - static_cast<qreal>(i) / kShadowSteps;
        p.setPen(QPen(QColor(0, 0, 0, static_cast<int>(kShadowAlpha * t * t)), 1));
        const qreal radius = std::max(0, kPanelRadius - i);
        QPainterPath ring;
        ring.addRoundedRect(r.adjusted(i, i, -i, -i), radius, radius);
        p.drawPath(ring);
    }
    p.restore();

    p.setPen(QPen(QColor(QStringLiteral("#2a2e38")), 1));
    p.setBrush(Qt::NoBrush);
    p.drawPath(path);
}

ResultDescriptionEditor::ResultDescriptionEditor(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_NoMousePropagation);

    m_card = new QFrame(this);
    m_card->setObjectName(QStringLiteral("descriptionCard"));
    m_card->setFixedSize(kEditorWidth, kEditorHeight);
    m_card->setStyleSheet(QStringLiteral(
        "QFrame#descriptionCard{"
        "background-color:#1c1f26;"
        "border:1px solid #2a2e38;"
        "border-radius:%1px;}"
        "QLabel{background:transparent;color:#e6e8ec;}"
        "QLabel#descriptionTitle{font-size:13pt;font-weight:600;}"
        "QPlainTextEdit{"
        "background-color:#14161b;"
        "color:#e6e8ec;"
        "border:1px solid #2a2e38;"
        "border-radius:8px;"
        "padding:8px 10px;"
        "selection-background-color:#6c8cff;"
        "selection-color:#0f1115;}"
        "QPlainTextEdit:focus{border:1px solid #6c8cff;}"
        "QPushButton{"
        "background-color:transparent;"
        "color:#8b93a1;"
        "border:1px solid #2a2e38;"
        "border-radius:8px;"
        "padding:8px 18px;"
        "font-size:10pt;}"
        "QPushButton:hover{background-color:#252a33;color:#e6e8ec;}"
        "QPushButton[primary=\"true\"]{"
        "background-color:#6c8cff;"
        "color:#0f1115;"
        "border:none;"
        "font-weight:600;}"
        "QPushButton[primary=\"true\"]:hover{background-color:#839eff;}")
        .arg(kEditorRadius));

    auto *layout = new QVBoxLayout(m_card);
    layout->setContentsMargins(kEditorPadding, kEditorPadding, kEditorPadding, kEditorPadding);
    layout->setSpacing(kEditorSpacing);

    auto *title = new QLabel(tr("Описание результата"), m_card);
    title->setObjectName(QStringLiteral("descriptionTitle"));
    layout->addWidget(title);

    m_edit = new QPlainTextEdit(m_card);
    m_edit->setPlaceholderText(tr("Введите описание…"));
    m_edit->setTabChangesFocus(true);
    layout->addWidget(m_edit, 1);

    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(kEditorButtonGap);
    buttons->addStretch();

    m_cancelButton = new QPushButton(tr("Отмена"), m_card);
    m_saveButton = new QPushButton(tr("Сохранить"), m_card);
    m_saveButton->setProperty("primary", true);

    for(QPushButton *button : {m_cancelButton, m_saveButton})
        button->setCursor(Qt::PointingHandCursor);

    buttons->addWidget(m_cancelButton);
    buttons->addWidget(m_saveButton);
    layout->addLayout(buttons);

    connect(m_cancelButton, &QPushButton::clicked, this, [this]{ hide(); });
    connect(m_saveButton, &QPushButton::clicked, this, [this]{
        emit saved(m_index, m_edit->toPlainText().toStdString());
        hide();
    });

    hide();
}

void ResultDescriptionEditor::open(int index, const PCString &description){
    m_index = index;
    if(parentWidget()) setGeometry(parentWidget()->rect());
    m_edit->setPlainText(QString::fromStdString(description));
    show();
    raise();
    m_edit->setFocus();
}

void ResultDescriptionEditor::resizeEvent(QResizeEvent *event){
    QWidget::resizeEvent(event);
    m_card->move((width() - m_card->width()) / 2, (height() - m_card->height()) / 2);
}

void ResultDescriptionEditor::paintEvent(QPaintEvent *){
    QPainter p(this);
    p.fillRect(rect(), QColor(0, 0, 0, kScrimAlpha));
}

void ResultDescriptionEditor::mousePressEvent(QMouseEvent *event){
    hide();
    event->accept();
}

void ResultDescriptionEditor::keyPressEvent(QKeyEvent *event){
    if(event->key() == Qt::Key_Escape){
        hide();
        return;
    }
    QWidget::keyPressEvent(event);
}