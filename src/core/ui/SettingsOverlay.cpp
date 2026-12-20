#include "SettingsOverlay.h"
#include "ZoomView.h"
#include "core/AppSettings.h"
#include "PcCalculator/PCDefines.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

namespace {
constexpr int kCardWidth           = 480;
constexpr int kCardPreferredHeight = 620;
constexpr int kCardMargin          = 24;
constexpr int kPadding             = 20;
constexpr int kSpacing             = 12;
constexpr int kBodySpacing         = 8;
constexpr int kScrimAlpha          = 150;
constexpr int kComboWidth          = 150;

constexpr const char *kStyle = R"QSS(
QFrame#settingsCard {
    background-color: #1c1f26;
    border: 1px solid #2a2e38;
    border-radius: 14px;
}
QLabel { background: transparent; color: #e6e8ec; }
QLabel#settingsTitle { font-size: 13pt; font-weight: 600; }
QLabel#settingsSection { color: #8b93a1; font-weight: 600; font-size: 9pt; }
QLabel#settingsHint { color: #8b93a1; font-size: 9pt; }
QScrollArea { background: transparent; border: none; }
QWidget#settingsBody { background: transparent; }
QComboBox {
    background-color: #14161b;
    color: #e6e8ec;
    border: 1px solid #2a2e38;
    border-radius: 8px;
    padding: 6px 10px;
}
QComboBox:hover, QComboBox:focus { border: 1px solid #6c8cff; }
QComboBox:disabled { color: #5b6270; }
QComboBox::drop-down { border: none; width: 22px; }
QComboBox QAbstractItemView {
    background-color: #1c1f26;
    color: #e6e8ec;
    border: 1px solid #2a2e38;
    selection-background-color: #2a2e38;
    selection-color: #e6e8ec;
    outline: 0;
}
QCheckBox { color: #e6e8ec; spacing: 8px; }
QCheckBox::indicator {
    width: 18px;
    height: 18px;
    border: 1px solid #2a2e38;
    border-radius: 5px;
    background-color: #14161b;
}
QCheckBox::indicator:hover { border: 1px solid #6c8cff; }
QCheckBox::indicator:checked { background-color: #6c8cff; border: 1px solid #6c8cff; }
QPushButton {
    background-color: transparent;
    color: #8b93a1;
    border: 1px solid #2a2e38;
    border-radius: 8px;
    padding: 8px 18px;
    font-size: 10pt;
}
QPushButton:hover { background-color: #252a33; color: #e6e8ec; }
QPushButton#settingsCloseButton {
    background-color: #6c8cff;
    color: #0f1115;
    border: none;
    font-weight: 600;
}
QPushButton#settingsCloseButton:hover { background-color: #839eff; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 0; }
QScrollBar::handle:vertical { background: #2a2e38; border-radius: 5px; min-height: 30px; }
QScrollBar::handle:vertical:hover { background: #353b47; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { width: 0; height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
)QSS";

void selectValue(QComboBox *box, int value){
    int index = box->findData(value);
    if(index < 0){
        box->addItem(QString::number(value), value);
        index = box->count() - 1;
    }
    box->setCurrentIndex(index);
}
}

SettingsOverlay::SettingsOverlay(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_NoMousePropagation);

    m_card = new QFrame(this);
    m_card->setObjectName(QStringLiteral("settingsCard"));
    m_card->setFixedWidth(kCardWidth);
    m_card->setStyleSheet(QString::fromLatin1(kStyle));

    auto *cardLayout = new QVBoxLayout(m_card);
    cardLayout->setContentsMargins(kPadding, kPadding, kPadding, kPadding);
    cardLayout->setSpacing(kSpacing);

    auto *title = new QLabel(tr("Настройки"), m_card);
    title->setObjectName(QStringLiteral("settingsTitle"));
    cardLayout->addWidget(title);

    auto *scroll = new QScrollArea(m_card);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->viewport()->setAutoFillBackground(false);
    auto *body = new QWidget;
    body->setObjectName(QStringLiteral("settingsBody"));
    auto *bodyLayout = new QVBoxLayout(body);
    bodyLayout->setContentsMargins(0, 0, 10, 0);
    bodyLayout->setSpacing(kBodySpacing);
    scroll->setWidget(body);
    cardLayout->addWidget(scroll, 1);

    auto section = [&](const QString &text){
        auto *label = new QLabel(text.toUpper(), body);
        label->setObjectName(QStringLiteral("settingsSection"));
        bodyLayout->addSpacing(6);
        bodyLayout->addWidget(label);
    };
    auto hint = [&](const QString &text){
        auto *label = new QLabel(text, body);
        label->setObjectName(QStringLiteral("settingsHint"));
        label->setWordWrap(true);
        bodyLayout->addWidget(label);
    };
    auto combo = [&]{
        auto *box = new QComboBox(body);
        box->setCursor(Qt::PointingHandCursor);
        box->setMinimumWidth(kComboWidth);
        return box;
    };
    auto row = [&](const QString &text, QWidget *field){
        auto *line = new QHBoxLayout;
        auto *label = new QLabel(text, body);
        label->setWordWrap(true);
        line->addWidget(label, 1);
        line->addWidget(field);
        bodyLayout->addLayout(line);
    };
    auto column = [&](const QString &text, QWidget *field){
        bodyLayout->addWidget(new QLabel(text, body));
        bodyLayout->addWidget(field);
    };
    auto check = [&](const QString &text){
        auto *box = new QCheckBox(text, body);
        box->setCursor(Qt::PointingHandCursor);
        bodyLayout->addWidget(box);
        return box;
    };

    section(tr("Интерфейс"));
    m_zoom = combo();
    for(int i = 0; i < ZoomView::levelCount(); ++i)
        m_zoom->addItem(QStringLiteral("%1%").arg(ZoomView::percentAt(i)), i);
    row(tr("Масштаб интерфейса"), m_zoom);

    section(tr("Файлы"));
    m_recent = combo();
    for(int value : {0, 5, 10, 12, 20, 30})
        m_recent->addItem(value == 0 ? tr("Не хранить") : QString::number(value), value);
    row(tr("Недавних файлов в списке"), m_recent);
    m_autosave = check(tr("Автосохранение"));
    m_autosaveMinutes = combo();
    for(int value : {1, 2, 5, 10, 15, 30, 60})
        m_autosaveMinutes->addItem(tr("%1 мин").arg(value), value);
    row(tr("Интервал автосохранения"), m_autosaveMinutes);
    hint(tr("Сохраняются только изменённые файлы, у которых уже есть путь."));

    section(tr("Редактирование"));
    m_history = combo();
    for(int value : {20, 50, 100, 200, 500, 1000})
        m_history->addItem(QString::number(value), value);
    row(tr("Глубина истории отмены"), m_history);
    m_matrix = combo();
    m_matrix->addItem(tr("Не выбрана"), -1);
    for(int type = 0; type < 4; ++type)
        m_matrix->addItem(QString::fromUtf8(PCCalc::mTypesNames[type + 1]), type);
    column(tr("Тип матрицы в новых и открытых заново окнах"), m_matrix);

    section(tr("Анализ и экспорт"));
    m_expand = check(tr("Разворачивать новые матрицы на полотне"));
    m_pageSize = combo();
    for(const char *name : {"A4", "A3", "A5", "Letter", "Legal"})
        m_pageSize->addItem(QString::fromLatin1(name), QString::fromLatin1(name));
    row(tr("Размер страницы при экспорте анализа"), m_pageSize);
    m_footer = check(tr("Колонтитул с названием и номером страницы"));
    bodyLayout->addStretch(1);

    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(8);
    auto *resetButton = new QPushButton(tr("Сбросить"), m_card);
    m_closeButton = new QPushButton(tr("Закрыть"), m_card);
    m_closeButton->setObjectName(QStringLiteral("settingsCloseButton"));
    for(QPushButton *button : {resetButton, m_closeButton}) button->setCursor(Qt::PointingHandCursor);
    buttons->addWidget(resetButton);
    buttons->addStretch();
    buttons->addWidget(m_closeButton);
    cardLayout->addLayout(buttons);

    for(QComboBox *box : {m_zoom, m_recent, m_autosaveMinutes, m_history, m_matrix, m_pageSize})
        connect(box, &QComboBox::currentIndexChanged, this, [this]{ store(); });
    for(QCheckBox *box : {m_autosave, m_expand, m_footer})
        connect(box, &QCheckBox::toggled, this, [this]{ store(); });
    connect(resetButton, &QPushButton::clicked, this, [this]{ reset(); });
    connect(m_closeButton, &QPushButton::clicked, this, [this]{ hide(); });

    hide();
}

void SettingsOverlay::open(){
    load();
    if(parentWidget()) setGeometry(parentWidget()->rect());
    show();
    raise();
    m_closeButton->setFocus();
}

void SettingsOverlay::load(){
    m_loading = true;
    selectValue(m_zoom, AppSettings::zoomLevel());
    selectValue(m_recent, AppSettings::recentFilesLimit());
    m_autosave->setChecked(AppSettings::autosaveEnabled());
    selectValue(m_autosaveMinutes, AppSettings::autosaveMinutes());
    selectValue(m_history, AppSettings::historyLimit());
    selectValue(m_matrix, AppSettings::defaultMatrixType());
    m_expand->setChecked(AppSettings::expandMatrices());
    const int pageIndex = m_pageSize->findData(AppSettings::exportPageSize());
    m_pageSize->setCurrentIndex(pageIndex < 0 ? 0 : pageIndex);
    m_footer->setChecked(AppSettings::exportFooter());
    m_autosaveMinutes->setEnabled(m_autosave->isChecked());
    m_loading = false;
}

void SettingsOverlay::store(){
    if(m_loading) return;
    AppSettings::setZoomLevel(m_zoom->currentData().toInt());
    AppSettings::setRecentFilesLimit(m_recent->currentData().toInt());
    AppSettings::setAutosaveEnabled(m_autosave->isChecked());
    AppSettings::setAutosaveMinutes(m_autosaveMinutes->currentData().toInt());
    AppSettings::setHistoryLimit(m_history->currentData().toInt());
    AppSettings::setDefaultMatrixType(m_matrix->currentData().toInt());
    AppSettings::setExpandMatrices(m_expand->isChecked());
    AppSettings::setExportPageSize(m_pageSize->currentData().toString());
    AppSettings::setExportFooter(m_footer->isChecked());
    m_autosaveMinutes->setEnabled(m_autosave->isChecked());
    emit changed();
}

void SettingsOverlay::reset(){
    AppSettings::resetAll();
    load();
    emit changed();
}

void SettingsOverlay::resizeEvent(QResizeEvent *event){
    QWidget::resizeEvent(event);
    const int h = qMax(240, qMin(kCardPreferredHeight, height() - 2 * kCardMargin));
    m_card->setGeometry((width() - kCardWidth) / 2, (height() - h) / 2, kCardWidth, h);
}

void SettingsOverlay::paintEvent(QPaintEvent *){
    QPainter p(this);
    p.fillRect(rect(), QColor(0, 0, 0, kScrimAlpha));
}

void SettingsOverlay::mousePressEvent(QMouseEvent *event){
    if(!m_card->geometry().contains(event->position().toPoint())) hide();
    event->accept();
}

void SettingsOverlay::keyPressEvent(QKeyEvent *event){
    if(event->key() == Qt::Key_Escape){
        hide();
        return;
    }
    QWidget::keyPressEvent(event);
}
