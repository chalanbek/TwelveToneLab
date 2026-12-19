#include "HomePage.h"
#include "core/RecentFiles.h"

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QEnterEvent>
#include <QFileInfo>
#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QKeySequence>
#include <QLabel>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <QPushButton>
#include <QRadialGradient>
#include <QScrollArea>
#include <QShowEvent>
#include <QVBoxLayout>
#include <QVariantAnimation>
#include <QtMath>
#include <algorithm>
#include <functional>

namespace {
const QColor kAccent(0x6c, 0x8c, 0xff);
const QColor kAccentHover(0x83, 0x9e, 0xff);
const QColor kPanel(0x1c, 0x1f, 0x26);
const QColor kHover(0x25, 0x2a, 0x33);
const QColor kBorder(0x2a, 0x2e, 0x38);
const QColor kText(0xe6, 0xe8, 0xec);
const QColor kMuted(0x8b, 0x93, 0xa1);
const QColor kDark(0x0f, 0x11, 0x15);
const QColor kDanger(0xff, 0x7b, 0x7b);

constexpr int kRowHeight = 58;
constexpr int kRowPadding = 12;
constexpr int kRowTextLeft = 62;
constexpr int kRowDateWidth = 108;
constexpr int kRemoveSize = 22;

constexpr int kRotationPeriodMs = 120000;
constexpr qreal kBackdropCenterX = 0.08;
constexpr qreal kBackdropCenterY = 1.02;
constexpr qreal kBackdropRadius = 0.62;
constexpr qreal kBackdropBoundsFactor = 1.15;

QRect backdropBounds(const QSize &size)
{
    const qreal radius = size.height() * kBackdropRadius * kBackdropBoundsFactor;
    const QPointF center(size.width() * kBackdropCenterX, size.height() * kBackdropCenterY);
    return QRectF(center.x() - radius, center.y() - radius, radius * 2, radius * 2).toAlignedRect();
}

void drawMotif(QPainter &p, const QPointF &center, qreal radius, const QColor &color, qreal alpha, bool labels,
               qreal rotation = 0.0)
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing);

    auto withAlpha = [&](qreal a){
        QColor c = color;
        c.setAlphaF(std::clamp(a, 0.0, 1.0));
        return c;
    };
    auto position = [&](int k){
        const qreal angle = qDegreesToRadians(-90.0 + 30.0 * k + rotation);
        return QPointF(center.x() + radius * qCos(angle), center.y() + radius * qSin(angle));
    };
    const qreal node = radius * 0.09;

    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(withAlpha(alpha), 1.5));
    p.drawEllipse(center, radius, radius);

    QPolygonF triad;
    for(int k : {0, 3, 7}) triad << position(k);
    p.setBrush(withAlpha(alpha * 0.3));
    p.drawPolygon(triad);

    if(labels){
        QFont f = p.font();
        f.setPixelSize(std::max(7, qRound(node * 1.2)));
        p.setFont(f);
    }
    for(int k = 0; k < 12; ++k){
        const bool on = (k == 0 || k == 3 || k == 7);
        p.setPen(QPen(withAlpha(alpha), 1.2));
        if(on) p.setBrush(withAlpha(alpha * 2.2));
        else p.setBrush(Qt::NoBrush);
        p.drawEllipse(position(k), node, node);
        if(labels){
            const QPointF c = position(k);
            p.setPen(on ? kDark : withAlpha(alpha * 1.6));
            p.drawText(QRectF(c.x() - node, c.y() - node, node * 2, node * 2), Qt::AlignCenter, QString::number(k));
        }
    }
    p.restore();
}

QString friendlyTime(const QFileInfo &info)
{
    if(!info.exists()) return QCoreApplication::translate("HomePage", "Не найден");
    const QDateTime time = info.lastModified();
    const qint64 days = time.date().daysTo(QDate::currentDate());
    const QString clock = QLocale().toString(time.time(), QLocale::ShortFormat);
    if(days == 0) return QCoreApplication::translate("HomePage", "Сегодня, %1").arg(clock);
    if(days == 1) return QCoreApplication::translate("HomePage", "Вчера, %1").arg(clock);
    return QLocale().toString(time.date(), QLocale::ShortFormat);
}

class MotifWidget : public QWidget {
public:
    explicit MotifWidget(QWidget *parent) : QWidget(parent){ setFixedSize(150, 150); }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        drawMotif(p, QRectF(rect()).center(), width() * 0.38, kAccent, 0.5, true);
    }
};

class ActionTile : public QPushButton {
public:
    enum class Icon { Plus, Folder };

    ActionTile(const QString &title, const QString &subtitle, const QString &hint,
               Icon icon, bool primary, QWidget *parent)
        : QPushButton(parent), m_title(title), m_subtitle(subtitle), m_hint(hint), m_icon(icon), m_primary(primary)
    {
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_Hover);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setFixedHeight(124);
        setMinimumWidth(170);
    }

    QSize sizeHint() const override { return QSize(260, 124); }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const bool hover = underMouse();
        const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);

        const QColor background = m_primary ? (hover ? kAccentHover : kAccent) : (hover ? kHover : kPanel);
        if(m_primary) p.setPen(Qt::NoPen);
        else p.setPen(QPen(hover ? kAccent : kBorder, 1));
        p.setBrush(background);
        p.drawRoundedRect(r, 14, 14);

        const QColor foreground = m_primary ? kDark : kText;
        QColor secondary = m_primary ? kDark : kMuted;
        if(m_primary) secondary.setAlpha(170);

        const QRectF badge(18, 16, 44, 44);
        p.setPen(Qt::NoPen);
        p.setBrush(m_primary ? QColor(15, 17, 21, 40) : QColor(108, 140, 255, 38));
        p.drawRoundedRect(badge, 12, 12);

        p.setPen(QPen(m_primary ? kDark : kAccent, 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        const QPointF c = badge.center();
        if(m_icon == Icon::Plus){
            p.drawLine(QPointF(c.x() - 9, c.y()), QPointF(c.x() + 9, c.y()));
            p.drawLine(QPointF(c.x(), c.y() - 9), QPointF(c.x(), c.y() + 9));
        }
        else{
            QPainterPath path;
            path.moveTo(c.x() - 11, c.y() + 8);
            path.lineTo(c.x() - 11, c.y() - 8);
            path.lineTo(c.x() - 3, c.y() - 8);
            path.lineTo(c.x(), c.y() - 5);
            path.lineTo(c.x() + 11, c.y() - 5);
            path.lineTo(c.x() + 11, c.y() + 8);
            path.closeSubpath();
            p.drawPath(path);
        }

        const int textWidth = width() - 36;
        QFont titleFont = font();
        titleFont.setPointSizeF(12);
        titleFont.setBold(true);
        p.setFont(titleFont);
        p.setPen(foreground);
        p.drawText(QRectF(18, 68, textWidth, 24), Qt::AlignVCenter | Qt::AlignLeft,
                   QFontMetrics(titleFont).elidedText(m_title, Qt::ElideRight, textWidth));

        QFont smallFont = font();
        smallFont.setPointSizeF(9);
        p.setFont(smallFont);
        p.setPen(secondary);
        p.drawText(QRectF(18, 94, textWidth, 20), Qt::AlignVCenter | Qt::AlignLeft,
                   QFontMetrics(smallFont).elidedText(m_subtitle, Qt::ElideRight, textWidth));
        p.drawText(QRectF(width() - 98, 18, 80, 20), Qt::AlignVCenter | Qt::AlignRight, m_hint);
    }

private:
    QString m_title;
    QString m_subtitle;
    QString m_hint;
    Icon m_icon;
    bool m_primary;
};

class RecentRow : public QWidget {
public:
    std::function<void()> onActivate;
    std::function<void()> onRemove;

    RecentRow(const QString &path, QWidget *parent)
        : QWidget(parent), m_info(path)
    {
        setFixedHeight(kRowHeight);
        setCursor(Qt::PointingHandCursor);
        setMouseTracking(true);
        setToolTip(QDir::toNativeSeparators(path));
        m_missing = !m_info.exists();
        m_date = friendlyTime(m_info);
    }

protected:
    void enterEvent(QEnterEvent *) override {
        m_hover = true;
        update();
    }

    void leaveEvent(QEvent *) override {
        m_hover = false;
        m_overRemove = false;
        update();
    }

    void mouseMoveEvent(QMouseEvent *event) override {
        const bool over = removeRect().contains(event->position().toPoint());
        if(over != m_overRemove){
            m_overRemove = over;
            update();
        }
    }

    void mousePressEvent(QMouseEvent *event) override {
        if(event->button() != Qt::LeftButton) return;
        if(removeRect().contains(event->position().toPoint())){
            if(onRemove) onRemove();
        }
        else if(onActivate) onActivate();
    }

    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        if(m_hover){
            p.setPen(Qt::NoPen);
            p.setBrush(kHover);
            p.drawRoundedRect(rect(), 10, 10);
        }

        const QColor tint = m_missing ? QColor(0x5b, 0x62, 0x70) : kAccent;
        const QRectF badge(kRowPadding, (height() - 38) / 2.0, 38, 38);
        QColor badgeFill = tint;
        badgeFill.setAlpha(34);
        p.setPen(Qt::NoPen);
        p.setBrush(badgeFill);
        p.drawRoundedRect(badge, 10, 10);
        drawMotif(p, badge.center(), 11, tint, 0.9, false);

        QFont nameFont = font();
        nameFont.setPointSizeF(10.5);
        nameFont.setBold(true);
        QFont smallFont = font();
        smallFont.setPointSizeF(9);

        const int nameWidth = width() - kRowTextLeft - kRowPadding - kRowDateWidth;
        const int pathWidth = width() - kRowTextLeft - kRowPadding - kRemoveSize - 8;

        p.setFont(nameFont);
        p.setPen(m_missing ? kMuted : kText);
        p.drawText(QRectF(kRowTextLeft, 9, nameWidth, 20), Qt::AlignVCenter | Qt::AlignLeft,
                   QFontMetrics(nameFont).elidedText(m_info.fileName(), Qt::ElideRight, nameWidth));

        p.setFont(smallFont);
        p.setPen(kMuted);
        p.drawText(QRectF(kRowTextLeft, 30, pathWidth, 18), Qt::AlignVCenter | Qt::AlignLeft,
                   QFontMetrics(smallFont).elidedText(QDir::toNativeSeparators(m_info.absolutePath()),
                                                     Qt::ElideMiddle, pathWidth));

        if(m_hover){
            const QRectF remove = removeRect();
            p.setPen(Qt::NoPen);
            p.setBrush(m_overRemove ? QColor(0x35, 0x3b, 0x47) : kBorder);
            p.drawEllipse(remove);
            p.setPen(m_overRemove ? kDanger : kMuted);
            p.drawText(remove, Qt::AlignCenter, QStringLiteral("\u2715"));
        }
        else{
            p.setPen(m_missing ? kDanger : kMuted);
            p.drawText(QRectF(width() - kRowPadding - kRowDateWidth, 9, kRowDateWidth, 20),
                       Qt::AlignVCenter | Qt::AlignRight, m_date);
        }
    }

private:
    QRect removeRect() const {
        return QRect(width() - kRowPadding - kRemoveSize, (height() - kRemoveSize) / 2, kRemoveSize, kRemoveSize);
    }

    QFileInfo m_info;
    QString m_date;
    bool m_missing = false;
    bool m_hover = false;
    bool m_overRemove = false;
};
}

HomePage::HomePage(QWidget *parent)
    : QWidget(parent)
{
    setStyleSheet(QStringLiteral(
        "QLabel#homeTitle{font-size:30pt;font-weight:700;color:#e6e8ec;}"
        "QLabel#homeSubtitle{font-size:11pt;color:#8b93a1;}"
        "QLabel[sectionTitle=\"true\"]{color:#8b93a1;font-weight:600;font-size:9pt;}"
        "QFrame#tipCard{background-color:rgba(28,31,38,200);border:1px solid #2a2e38;border-radius:12px;}"
        "QFrame#tipAccent{background-color:#6c8cff;border:none;border-radius:1px;}"
        "QLabel#tipText{font-size:10pt;color:#c9ced8;}"
        "QFrame#recentPanel{background-color:rgba(28,31,38,235);border:1px solid #2a2e38;border-radius:14px;}"
        "QLabel#recentTitle{font-size:13pt;font-weight:600;}"
        "QLabel#emptyTitle{font-size:12pt;font-weight:600;}"
        "QLabel#emptyText{color:#8b93a1;}"
        "QScrollArea{background:transparent;border:none;}"
        "QWidget#recentContainer{background:transparent;}"
        "QPushButton#homeLink{padding:4px 10px;font-size:9pt;}"));

    auto *outer = new QHBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    auto *content = new QWidget(this);
    content->setMaximumWidth(1240);
    auto *contentLayout = new QHBoxLayout(content);
    contentLayout->setContentsMargins(48, 40, 48, 32);
    contentLayout->setSpacing(40);
    contentLayout->addWidget(buildLeftColumn(content), 5);
    contentLayout->addWidget(buildRecentPanel(content), 4);

    outer->addStretch(1);
    outer->addWidget(content, 100);
    outer->addStretch(1);

    m_rotation = new QVariantAnimation(this);
    m_rotation->setStartValue(0.0);
    m_rotation->setEndValue(360.0);
    m_rotation->setDuration(kRotationPeriodMs);
    m_rotation->setLoopCount(-1);
    m_rotation->setEasingCurve(QEasingCurve::Linear);
    connect(m_rotation, &QVariantAnimation::valueChanged, this, [this](const QVariant &value){
        m_angle = value.toReal();
        update(backdropBounds(size()));
    });

    refreshRecent();
}

QWidget *HomePage::buildLeftColumn(QWidget *parent)
{
    auto *column = new QWidget(parent);
    auto *layout = new QVBoxLayout(column);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);

    auto *title = new QLabel(QCoreApplication::applicationName(), column);
    title->setObjectName(QStringLiteral("homeTitle"));
    auto *subtitle = new QLabel(tr("Калькулятор звуковысотных классов на основе теории множеств Аллена Форта"), column);
    subtitle->setObjectName(QStringLiteral("homeSubtitle"));
    subtitle->setWordWrap(true);
    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addSpacing(14);

    auto *tiles = new QHBoxLayout;
    tiles->setSpacing(14);
    auto *createTile = new ActionTile(tr("Новый файл"), tr("Начать с чистого листа"),
                                      QKeySequence(QKeySequence::New).toString(QKeySequence::NativeText),
                                      ActionTile::Icon::Plus, true, column);
    auto *openTile = new ActionTile(tr("Открыть файл"), tr("Продолжить работу над проектом"),
                                    QKeySequence(QKeySequence::Open).toString(QKeySequence::NativeText),
                                    ActionTile::Icon::Folder, false, column);
    tiles->addWidget(createTile);
    tiles->addWidget(openTile);
    layout->addLayout(tiles);
    connect(createTile, &QPushButton::clicked, this, &HomePage::newRequested);
    connect(openTile, &QPushButton::clicked, this, &HomePage::openRequested);

    layout->addSpacing(18);
    auto *tipTitle = new QLabel(tr("Знаете ли вы?").toUpper(), column);
    tipTitle->setProperty("sectionTitle", true);
    layout->addWidget(tipTitle);

    auto *tipCard = new QFrame(column);
    tipCard->setObjectName(QStringLiteral("tipCard"));
    auto *tipRow = new QHBoxLayout(tipCard);
    tipRow->setContentsMargins(16, 14, 12, 10);
    tipRow->setSpacing(14);

    auto *accent = new QFrame(tipCard);
    accent->setObjectName(QStringLiteral("tipAccent"));
    accent->setFixedWidth(3);
    tipRow->addWidget(accent);

    auto *tipColumn = new QVBoxLayout;
    tipColumn->setSpacing(6);
    m_tipLabel = new QLabel(tipCard);
    m_tipLabel->setObjectName(QStringLiteral("tipText"));
    m_tipLabel->setWordWrap(true);
    m_tipLabel->setMinimumHeight(76);
    m_tipLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    tipColumn->addWidget(m_tipLabel);

    auto *nextTip = new QPushButton(tr("Следующий совет"), tipCard);
    nextTip->setObjectName(QStringLiteral("homeLink"));
    nextTip->setCursor(Qt::PointingHandCursor);
    auto *tipFooter = new QHBoxLayout;
    tipFooter->addStretch(1);
    tipFooter->addWidget(nextTip);
    tipColumn->addLayout(tipFooter);
    tipRow->addLayout(tipColumn, 1);

    layout->addWidget(tipCard);
    connect(nextTip, &QPushButton::clicked, this, [this]{ showTip(m_tipIndex + 1); });
    showTip(QDate::currentDate().dayOfYear());

    layout->addStretch(1);

    auto *links = new QHBoxLayout;
    links->setSpacing(4);
    auto *helpButton = new QPushButton(tr("Справка"), column);
    auto *shortcutsButton = new QPushButton(tr("Горячие клавиши"), column);
    for(QPushButton *button : {helpButton, shortcutsButton}){
        button->setObjectName(QStringLiteral("homeLink"));
        button->setCursor(Qt::PointingHandCursor);
        links->addWidget(button);
    }
    links->addStretch(1);
    layout->addLayout(links);
    connect(helpButton, &QPushButton::clicked, this, &HomePage::helpRequested);
    connect(shortcutsButton, &QPushButton::clicked, this, &HomePage::shortcutsRequested);

    return column;
}

QWidget *HomePage::buildRecentPanel(QWidget *parent)
{
    auto *panel = new QFrame(parent);
    panel->setObjectName(QStringLiteral("recentPanel"));
    panel->setMinimumWidth(300);
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(10);

    auto *header = new QHBoxLayout;
    auto *title = new QLabel(tr("Недавние файлы"), panel);
    title->setObjectName(QStringLiteral("recentTitle"));
    m_clearButton = new QPushButton(tr("Очистить"), panel);
    m_clearButton->setObjectName(QStringLiteral("homeLink"));
    m_clearButton->setCursor(Qt::PointingHandCursor);
    header->addWidget(title);
    header->addStretch(1);
    header->addWidget(m_clearButton);
    layout->addLayout(header);

    auto *scroll = new QScrollArea(panel);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->viewport()->setAutoFillBackground(false);

    m_recentContainer = new QWidget;
    m_recentContainer->setObjectName(QStringLiteral("recentContainer"));
    m_recentLayout = new QVBoxLayout(m_recentContainer);
    m_recentLayout->setContentsMargins(0, 0, 0, 0);
    m_recentLayout->setSpacing(4);
    scroll->setWidget(m_recentContainer);
    layout->addWidget(scroll, 1);

    connect(m_clearButton, &QPushButton::clicked, this, [this]{
        RecentFiles::clear();
        refreshRecent();
    });

    return panel;
}

QWidget *HomePage::buildEmptyState(QWidget *parent)
{
    auto *state = new QWidget(parent);
    auto *layout = new QVBoxLayout(state);
    layout->setContentsMargins(0, 24, 0, 0);
    layout->setSpacing(8);
    layout->setAlignment(Qt::AlignHCenter);

    auto *motif = new MotifWidget(state);
    auto *title = new QLabel(tr("Пока ничего нет"), state);
    title->setObjectName(QStringLiteral("emptyTitle"));
    title->setAlignment(Qt::AlignCenter);
    auto *text = new QLabel(tr("Созданные и открытые файлы появятся здесь"), state);
    text->setObjectName(QStringLiteral("emptyText"));
    text->setAlignment(Qt::AlignCenter);
    text->setWordWrap(true);

    layout->addWidget(motif, 0, Qt::AlignHCenter);
    layout->addWidget(title);
    layout->addWidget(text);
    return state;
}

void HomePage::showTip(int index)
{
    const QStringList tips {
        tr("Всего существует 208 классов множеств Форта: от трихордов до нонахордов."),
        tr("Z-родственные наборы, например 4-Z15 и 4-Z29, имеют одинаковый вектор интервалов, "
           "но не переходят друг в друга ни транспозицией, ни инверсией."),
        tr("Вектор интервалов показывает, сколько раз в наборе встречается каждый из шести "
           "интервальных классов, от 1 до 6."),
        tr("Простая форма — самая компактная запись набора, начинающаяся с нуля. "
           "Транспозиция и инверсия не меняют класс множества."),
        tr("Нормальная форма — самое плотное расположение набора в пределах октавы."),
        tr("Увеличенное трезвучие 0 4 8 совпадает с самим собой при транспозиции на 4 и на 8 полутонов.")
    };
    const int count = static_cast<int>(tips.size());
    m_tipIndex = ((index % count) + count) % count;
    m_tipLabel->setText(tips.at(m_tipIndex));
}

void HomePage::refreshRecent()
{
    while(QLayoutItem *item = m_recentLayout->takeAt(0)){
        if(QWidget *widget = item->widget()){
            widget->hide();
            widget->deleteLater();
        }
        delete item;
    }

    const QStringList paths = RecentFiles::paths();
    m_clearButton->setVisible(!paths.isEmpty());

    if(paths.isEmpty()){
        m_recentLayout->addWidget(buildEmptyState(m_recentContainer));
        m_recentLayout->addStretch(1);
        return;
    }

    for(const QString &path : paths){
        auto *row = new RecentRow(path, m_recentContainer);
        row->onActivate = [this, path]{ emit recentRequested(path); };
        row->onRemove = [this, path]{
            RecentFiles::remove(path);
            refreshRecent();
        };
        m_recentLayout->addWidget(row);
    }
    m_recentLayout->addStretch(1);
}

void HomePage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if(m_rotation->state() == QAbstractAnimation::Paused) m_rotation->resume();
    else if(m_rotation->state() == QAbstractAnimation::Stopped) m_rotation->start();
}

void HomePage::hideEvent(QHideEvent *event)
{
    QWidget::hideEvent(event);
    if(m_rotation->state() == QAbstractAnimation::Running) m_rotation->pause();
}

void HomePage::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), QColor(0x14, 0x16, 0x1b));
    p.setRenderHint(QPainter::Antialiasing);

    const qreal w = width();
    const qreal h = height();
    QRadialGradient glow(QPointF(w * 0.85, h * 0.05), std::max(w, h) * 0.65);
    glow.setColorAt(0, QColor(108, 140, 255, 46));
    glow.setColorAt(1, QColor(108, 140, 255, 0));
    p.fillRect(rect(), QBrush(glow));

    drawMotif(p, QPointF(w * kBackdropCenterX, h * kBackdropCenterY), h * kBackdropRadius,
              kAccent, 0.10, false, m_angle);
}
