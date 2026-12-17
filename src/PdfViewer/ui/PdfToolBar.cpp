#include "PdfToolBar.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QColorDialog>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>
#include <algorithm>

namespace {
constexpr int kToolSide      = 36;
constexpr int kSwatchSide    = 20;
constexpr int kSpacing       = 4;
constexpr int kMinLineWidth  = 1;
constexpr int kMaxLineWidth  = 20;
constexpr int kMinFontSize   = 6;
constexpr int kMaxFontSize   = 72;
constexpr int kFontSizeStep  = 2;

struct ToolKey {
    PdfTool tool;
    char label;
    int latin;
    int cyrillic;
};

constexpr ToolKey kToolKeys[] = {
    {PdfTool::Pan,         'H', Qt::Key_H, 0x0420},
    {PdfTool::Rectangle,   'S', Qt::Key_S, 0x042B},
    {PdfTool::NormalForm,  'N', Qt::Key_N, 0x0422},
    {PdfTool::PrimeForm,   'P', Qt::Key_P, 0x0417},
    {PdfTool::ForteNumber, 'F', Qt::Key_F, 0x0410},
    {PdfTool::IcVector,    'V', Qt::Key_V, 0x041C}
};

QChar toolKeyLabel(PdfTool tool){
    for(const ToolKey &key : kToolKeys)
        if(key.tool == tool) return QLatin1Char(key.label);
    return QChar();
}

const char *const kColors[] = {"#000000", "#e53935", "#1e63ff", "#1b9e4b", "#f08c00"};

class ToolButton : public QAbstractButton {
public:
    ToolButton(PdfTool tool, const QString &toolTip, QWidget *parent)
        : QAbstractButton(parent), m_tool(tool)
    {
        setToolTip(QStringLiteral("%1 (%2)").arg(toolTip).arg(toolKeyLabel(tool)));
        setCheckable(true);
        setFixedSize(kToolSide, kToolSide);
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_Hover);
    }

    void setKeyVisible(bool visible){
        m_keyVisible = visible;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        const QColor background(isChecked() ? "#6c8cff" : underMouse() ? "#353b47" : "#252a33");
        const QColor foreground(isChecked() ? "#0f1115" : "#e6e8ec");
        p.setPen(Qt::NoPen);
        p.setBrush(background);
        p.drawRoundedRect(rect(), 9, 9);

        if(m_keyVisible){
            QFont keyFont = font();
            keyFont.setBold(true);
            keyFont.setPixelSize(9);
            p.setFont(keyFont);
            p.setPen(isChecked() ? foreground : QColor("#6c8cff"));
            p.drawText(QRect(0, 0, width() - 3, height() - 1), Qt::AlignRight | Qt::AlignBottom,
                       QString(toolKeyLabel(m_tool)));
            p.translate(2, 1);
            p.scale(0.85, 0.85);
        }

        p.setPen(QPen(foreground, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        const QPointF c = QRectF(rect()).center();

        if(m_tool == PdfTool::Pan){
            for(int i = 0; i < 4; ++i){
                p.save();
                p.translate(c);
                p.rotate(90 * i);
                p.drawLine(QPointF(0, 0), QPointF(0, -10));
                p.drawLine(QPointF(0, -10), QPointF(-3, -7));
                p.drawLine(QPointF(0, -10), QPointF(3, -7));
                p.restore();
            }
            return;
        }
        if(m_tool == PdfTool::Rectangle){
            p.drawRoundedRect(QRectF(c.x() - 11, c.y() - 8, 22, 16), 5, 5);
            return;
        }

        QFont f = font();
        f.setBold(true);
        f.setPixelSize(m_tool == PdfTool::ForteNumber ? 11 : 15);
        p.setFont(f);
        p.drawText(rect(), Qt::AlignCenter, label());
    }

private:
    QString label() const {
        switch(m_tool){
        case PdfTool::NormalForm:  return QStringLiteral("[ ]");
        case PdfTool::PrimeForm:   return QStringLiteral("( )");
        case PdfTool::ForteNumber: return QStringLiteral("3-11");
        case PdfTool::IcVector:    return QStringLiteral("< >");
        default:                   return QString();
        }
    }

    PdfTool m_tool;
    bool m_keyVisible = false;
};

class Swatch : public QAbstractButton {
public:
    Swatch(const QColor &color, const QString &toolTip, QWidget *parent)
        : QAbstractButton(parent), m_color(color)
    {
        setToolTip(toolTip);
        setCheckable(true);
        setFixedSize(kSwatchSide, kSwatchSide);
        setCursor(Qt::PointingHandCursor);
    }

    QColor color() const { return m_color; }

    void setColor(const QColor &color){
        m_color = color;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QRectF r = QRectF(rect()).adjusted(1, 1, -1, -1);
        p.setPen(QPen(QColor(isChecked() ? "#e6e8ec" : "#5b6270"), isChecked() ? 2 : 1));
        p.setBrush(m_color.isValid() ? m_color : QColor("#252a33"));
        p.drawRoundedRect(r, 6, 6);
        if(!m_color.isValid()){
            p.setPen(QColor("#e6e8ec"));
            p.drawText(rect(), Qt::AlignCenter, QStringLiteral("…"));
        }
    }

private:
    QColor m_color;
};

QFrame *makeSeparator(QWidget *parent){
    auto *line = new QFrame(parent);
    line->setFixedHeight(1);
    line->setStyleSheet(QStringLiteral("background-color: #2a2e38;"));
    return line;
}
}

PdfToolBar::PdfToolBar(QWidget *parent)
    : QWidget(parent)
{
    setFixedWidth(kToolSide);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(kSpacing);

    const std::pair<PdfTool, QString> tools[] = {
        {PdfTool::Pan,         tr("Перемещение по странице")},
        {PdfTool::Rectangle,   tr("Выделить область")},
        {PdfTool::NormalForm,  tr("Нормальная форма")},
        {PdfTool::PrimeForm,   tr("Простая форма")},
        {PdfTool::ForteNumber, tr("Номер Форта")},
        {PdfTool::IcVector,    tr("Вектор интервальных классов")}
    };
    m_tools = new QButtonGroup(this);
    auto *toolGroup = m_tools;
    for(const auto &[tool, toolTip] : tools){
        auto *button = new ToolButton(tool, toolTip, this);
        toolGroup->addButton(button, static_cast<int>(tool));
        layout->addWidget(button);
    }
    m_panButton = toolGroup->button(static_cast<int>(PdfTool::Pan));
    m_panButton->setChecked(true);
    connect(toolGroup, &QButtonGroup::idClicked, this, [this](int id){
        m_tool = static_cast<PdfTool>(id);
        updateSizeLabel();
        emit toolChanged();
    });

    layout->addWidget(makeSeparator(this));

    auto makeStepButton = [this](const QString &text, int step){
        auto *button = new QPushButton(text, this);
        button->setFixedSize(kToolSide, 24);
        button->setCursor(Qt::PointingHandCursor);
        button->setStyleSheet(QStringLiteral("padding: 0px;"));
        connect(button, &QPushButton::clicked, this, [this, step]{ changeSize(step); });
        return button;
    };
    m_sizeLabel = new QLabel(this);
    m_sizeLabel->setAlignment(Qt::AlignCenter);
    auto *increase = makeStepButton(QStringLiteral("+"), 1);
    auto *decrease = makeStepButton(QStringLiteral("−"), -1);
    increase->setToolTip(tr("Увеличить размер (+)"));
    decrease->setToolTip(tr("Уменьшить размер (−)"));
    layout->addWidget(increase);
    layout->addWidget(m_sizeLabel);
    layout->addWidget(decrease);

    layout->addWidget(makeSeparator(this));

    auto *colorGroup = new QButtonGroup(this);
    for(const char *name : kColors){
        auto *swatch = new Swatch(QColor(name), tr("Цвет"), this);
        colorGroup->addButton(swatch);
        m_swatches.push_back(swatch);
        layout->addWidget(swatch, 0, Qt::AlignHCenter);
        connect(swatch, &QAbstractButton::clicked, this, [this, swatch]{ requestColor(swatch->color()); });
    }
    auto *custom = new Swatch(QColor(), tr("Другой цвет…"), this);
    colorGroup->addButton(custom);
    m_swatches.push_back(custom);
    layout->addWidget(custom, 0, Qt::AlignHCenter);
    connect(custom, &QAbstractButton::clicked, this, &PdfToolBar::pickColor);
    static_cast<Swatch *>(m_swatches.front())->setChecked(true);

    layout->addStretch();
    updateSizeLabel();
}

PdfTool PdfToolBar::tool() const{
    return m_tool;
}

void PdfToolBar::reset(){
    m_panButton->click();
}

bool PdfToolBar::handleKey(int key){
    if(key == Qt::Key_Plus || key == Qt::Key_Equal){
        changeSize(1);
        return true;
    }
    if(key == Qt::Key_Minus || key == Qt::Key_Underscore){
        changeSize(-1);
        return true;
    }
    for(const ToolKey &toolKey : kToolKeys){
        if(key != toolKey.latin && key != toolKey.cyrillic) continue;
        m_tools->button(static_cast<int>(toolKey.tool))->click();
        return true;
    }
    return false;
}

void PdfToolBar::setShortcutsVisible(bool visible){
    for(QAbstractButton *button : m_tools->buttons())
        static_cast<ToolButton *>(button)->setKeyVisible(visible);
}

void PdfToolBar::setStyle(const PdfStyle &style){
    m_style = style;
    const QColor color = QColor::fromRgb(style.color);
    Swatch *match = nullptr;
    for(QWidget *widget : m_swatches){
        auto *swatch = static_cast<Swatch *>(widget);
        if(!match && swatch->color() == color) match = swatch;
    }
    if(!match){
        match = static_cast<Swatch *>(m_swatches.back());
        match->setColor(color);
    }
    match->setChecked(true);
    updateSizeLabel();
}

void PdfToolBar::requestColor(const QColor &color){
    PdfStyle style = m_style;
    style.color = color.rgb();
    emit styleRequested(style);
}

void PdfToolBar::pickColor(){
    const QColor picked = QColorDialog::getColor(QColor::fromRgb(m_style.color), nullptr, tr("Цвет пометки"));
    if(picked.isValid()) requestColor(picked);
    setStyle(m_style);
}

void PdfToolBar::changeSize(int step){
    PdfStyle style = m_style;
    if(m_tool == PdfTool::Rectangle || m_tool == PdfTool::Pan)
        style.lineWidth = std::clamp(style.lineWidth + step, kMinLineWidth, kMaxLineWidth);
    else
        style.fontSize = std::clamp(style.fontSize + step * kFontSizeStep, kMinFontSize, kMaxFontSize);
    emit styleRequested(style);
}

void PdfToolBar::updateSizeLabel(){
    const bool line = m_tool == PdfTool::Rectangle || m_tool == PdfTool::Pan;
    m_sizeLabel->setText(QString::number(line ? m_style.lineWidth : m_style.fontSize));
    m_sizeLabel->setToolTip(line ? tr("Толщина линии") : tr("Размер шрифта"));
}
