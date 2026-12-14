#include "HelpOverlay.h"

#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QTextBrowser>
#include <QTextCursor>
#include <QTextEdit>
#include <QVBoxLayout>

namespace {
constexpr int kMaxCardWidth  = 780;
constexpr int kMaxCardHeight = 740;
constexpr int kCardMargin    = 24;
constexpr int kCardPadding   = 20;
constexpr int kCardSpacing   = 12;
constexpr int kScrimAlpha    = 150;

constexpr const char *kOverlayStyle = R"QSS(
QFrame#helpCard {
    background-color: #1c1f26;
    border: 1px solid #2a2e38;
    border-radius: 14px;
}
QLabel#helpTitle {
    background: transparent;
    color: #e6e8ec;
    font-size: 14pt;
    font-weight: 600;
}
QTextBrowser#helpBrowser {
    background-color: #14161b;
    color: #e6e8ec;
    border: 1px solid #2a2e38;
    border-radius: 8px;
    padding: 10px 12px;
    selection-background-color: #6c8cff;
    selection-color: #0f1115;
}
QComboBox#helpFilter {
    background-color: #14161b;
    color: #e6e8ec;
    border: 1px solid #2a2e38;
    border-radius: 8px;
    padding: 6px 10px;
    min-width: 180px;
}
QComboBox#helpFilter:hover {
    border: 1px solid #6c8cff;
}
QComboBox#helpFilter::drop-down {
    border: none;
    width: 22px;
}
QComboBox#helpFilter QAbstractItemView {
    background-color: #1c1f26;
    color: #e6e8ec;
    border: 1px solid #2a2e38;
    selection-background-color: #2a2e38;
    selection-color: #e6e8ec;
    outline: 0;
}
QPushButton#helpCloseButton {
    background-color: #6c8cff;
    color: #0f1115;
    border: none;
    border-radius: 8px;
    padding: 8px 18px;
    font-size: 10pt;
    font-weight: 600;
}
QPushButton#helpCloseButton:hover {
    background-color: #839eff;
}
)QSS";
}

HelpOverlay::HelpOverlay(QWidget *parent)
    : QWidget(parent)
{
    m_card = new QFrame(this);
    m_card->setObjectName(QStringLiteral("helpCard"));
    m_card->setStyleSheet(QString::fromUtf8(kOverlayStyle));

    auto *layout = new QVBoxLayout(m_card);
    layout->setContentsMargins(kCardPadding, kCardPadding, kCardPadding, kCardPadding);
    layout->setSpacing(kCardSpacing);

    auto *titleRow = new QHBoxLayout;
    m_title = new QLabel(m_card);
    m_title->setObjectName(QStringLiteral("helpTitle"));
    titleRow->addWidget(m_title);
    titleRow->addStretch();

    m_filter = new QComboBox(m_card);
    m_filter->setObjectName(QStringLiteral("helpFilter"));
    m_filter->setCursor(Qt::PointingHandCursor);
    m_filter->hide();
    titleRow->addWidget(m_filter);
    layout->addLayout(titleRow);

    m_browser = new QTextBrowser(m_card);
    m_browser->setObjectName(QStringLiteral("helpBrowser"));
    m_browser->setOpenExternalLinks(true);
    m_browser->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_browser->setLineWrapMode(QTextEdit::WidgetWidth);
    layout->addWidget(m_browser, 1);

    auto *buttons = new QHBoxLayout;
    buttons->addStretch();

    m_closeButton = new QPushButton(tr("Закрыть"), m_card);
    m_closeButton->setObjectName(QStringLiteral("helpCloseButton"));
    m_closeButton->setCursor(Qt::PointingHandCursor);
    buttons->addWidget(m_closeButton);
    layout->addLayout(buttons);

    connect(m_closeButton, &QPushButton::clicked, this, &QWidget::hide);
    connect(m_filter, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &HelpOverlay::filterChanged);

    hide();
}

void HelpOverlay::setFilterItems(const QStringList &items)
{
    QSignalBlocker blocker(m_filter);
    m_filter->clear();
    m_filter->addItems(items);
}

void HelpOverlay::showMarkdown(const QString &title, const QString &markdown,
                               const QString &html, bool withFilter)
{
    m_title->setText(title);
    m_filter->setVisible(withFilter && m_filter->count() > 0);
    m_browser->setMarkdown(markdown);
    if(!html.isEmpty()){
        QTextCursor cursor = m_browser->textCursor();
        cursor.movePosition(QTextCursor::End);
        cursor.insertBlock();
        cursor.insertHtml(html);
    }
    m_browser->verticalScrollBar()->setValue(0);
    if(!isVisible()) present();
}

void HelpOverlay::showHtml(const QString &title, const QString &html)
{
    m_title->setText(title);
    m_filter->hide();
    m_browser->setHtml(html);
    m_browser->verticalScrollBar()->setValue(0);
    if(!isVisible()) present();
}

void HelpOverlay::present()
{
    if(parentWidget()) setGeometry(parentWidget()->rect());
    show();
    raise();
    m_closeButton->setFocus();
}

void HelpOverlay::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    const int w = qMax(1, qMin(kMaxCardWidth, width() - 2 * kCardMargin));
    const int h = qMax(1, qMin(kMaxCardHeight, height() - 2 * kCardMargin));
    m_card->setGeometry((width() - w) / 2, (height() - h) / 2, w, h);
}

void HelpOverlay::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), QColor(0, 0, 0, kScrimAlpha));
}

void HelpOverlay::mousePressEvent(QMouseEvent *event)
{
    if(!m_card->geometry().contains(event->position().toPoint())) hide();
    event->accept();
}

void HelpOverlay::keyPressEvent(QKeyEvent *event)
{
    if(event->key() == Qt::Key_Escape){
        hide();
        return;
    }
    QWidget::keyPressEvent(event);
}