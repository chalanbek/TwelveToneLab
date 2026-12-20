#include "AnalysisPanel.h"
#include "core/AppSettings.h"

#include <QApplication>
#include <QEnterEvent>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMetaObject>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QPointer>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QShortcut>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <algorithm>
#include <functional>
#include <iterator>
#include <memory>

namespace {
constexpr int kPanelSpacing    = 10;
constexpr int kSurfaceMargin   = 6;
constexpr int kCardMargin      = 12;
constexpr int kCardSpacing     = 10;
constexpr int kActionSize      = 20;
constexpr int kActionSpacing   = 4;
constexpr int kActionsInset    = 6;
constexpr int kPaletteMinWidth = 190;
constexpr int kPaletteMaxWidth = 260;
constexpr int kEdgeScroll      = 28;
constexpr int kScrollStep      = 14;
constexpr int kEditorMinHeight = 220;
constexpr int kToolSide        = 28;

constexpr const char *kPanelStyle = R"QSS(
QLabel { background: transparent; color: #e6e8ec; }
QLabel#analysisSection { color: #8b93a1; font-weight: 600; }
QLabel#analysisHint { color: #8b93a1; }
QLabel#normalFormLabel { font-size: 11pt; }
QLabel#canvasNormalFormLabel { font-size: 13pt; }
QLabel#forteLabel { color: #6c8cff; font-weight: 600; font-size: 9pt; }
QLabel#detailLabel { color: #8b93a1; font-size: 9pt; }
QLabel#descriptionLabel { color: #c9ced8; }
QLabel#analysisError { color: #ff7b7b; }
QLabel#matrixCaption { color: #8b93a1; font-weight: 600; }
QLabel#matrixCell { color: #e6e8ec; }
QLabel#matrixToggle { color: #8b93a1; }
QScrollArea { background: transparent; border: none; }
QWidget#analysisContainer { background: transparent; }
QFrame#analysisSurface { background-color: #14161b; border: 1px solid #2a2e38; border-radius: 12px; }
QFrame#analysisCard { background-color: #1c1f26; border: 1px solid #2a2e38; border-radius: 12px; }
QFrame#analysisCard[editing="true"] { border: 1px solid #6c8cff; }
QFrame#analysisCard[missing="true"] { border: 1px dashed #5b6270; }
QWidget#analysisActions { background-color: rgba(28, 31, 38, 235); border-radius: 10px; }
QToolButton { background-color: #2a2e38; border: none; border-radius: 10px; color: #8b93a1; font-size: 9pt; padding: 0px; }
QToolButton:hover { background-color: #353b47; color: #e6e8ec; }
QToolButton#dangerActionButton:hover { color: #ff7b7b; }
QPlainTextEdit {
    background-color: #14161b;
    color: #e6e8ec;
    border: 1px solid #2a2e38;
    border-radius: 8px;
    padding: 6px 8px;
    selection-background-color: #6c8cff;
    selection-color: #0f1115;
}
QPlainTextEdit:focus { border: 1px solid #6c8cff; }
QPushButton[secondary="true"] { border: 1px solid #2a2e38; padding: 6px 12px; }
QPushButton[primary="true"] { background-color: #6c8cff; color: #0f1115; font-weight: 600; padding: 6px 14px; }
QPushButton[primary="true"]:hover { background-color: #839eff; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 0; }
QScrollBar::handle:vertical { background: #2a2e38; border-radius: 5px; min-height: 30px; }
QScrollBar::handle:vertical:hover { background: #353b47; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { width: 0; height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
)QSS";

AnalysisItem makeItem(AnalysisItem::Type type, int id){
    AnalysisItem item;
    item.type = type;
    item.refId = id;
    return item;
}

void clearLayout(QLayout *layout){
    while(QLayoutItem *item = layout->takeAt(0)){
        if(QWidget *widget = item->widget()){
            widget->hide();
            widget->deleteLater();
        }
        delete item;
    }
}

QLabel *makeLabel(const QString &text, const char *name, QWidget *parent){
    auto *label = new QLabel(text, parent);
    label->setObjectName(QLatin1String(name));
    label->setAttribute(Qt::WA_TransparentForMouseEvents);
    label->setWordWrap(true);
    return label;
}

void ignoreWidth(QLabel *label){
    QSizePolicy policy = label->sizePolicy();
    policy.setHorizontalPolicy(QSizePolicy::Ignored);
    label->setSizePolicy(policy);
}

QLabel *makeHint(const QString &text){
    auto *label = new QLabel(text);
    label->setObjectName(QStringLiteral("analysisHint"));
    label->setWordWrap(true);
    return label;
}

QScrollArea *makeScroll(QWidget *parent){
    auto *scroll = new QScrollArea(parent);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->viewport()->setAutoFillBackground(false);
    return scroll;
}

QString makeSignature(const AnalysisState &state, const std::vector<PCResult> &results){
    QString s;
    auto field = [&s](const PCString &value){
        const QString text = QString::fromStdString(value);
        s += QString::number(text.size()) + QLatin1Char(':') + text + QLatin1Char('|');
    };
    for(const AnalysisTextBlock &block : state.texts){
        s += QLatin1Char('T') + QString::number(block.id) + QLatin1Char('|');
        field(block.text);
    }
    for(const AnalysisItem &item : state.canvas){
        s += QLatin1Char('C') + QString::number(static_cast<int>(item.type)) + QLatin1Char(':')
           + QString::number(item.refId) + QLatin1Char(':') + QString::number(item.matrixType);
        for(int pc : item.pcs) s += QLatin1Char(',') + QString::number(pc);
        s += QLatin1Char('|');
    }
    for(const PCResult &result : results){
        s += QLatin1Char('R') + QString::number(result.getId()) + QLatin1Char('|');
        field(result.getNormalForm());
        field(result.getForteNumber());
        field(result.getPrimeForm());
        field(result.getVector());
        field(result.getDesription());
    }
    return s;
}

void wrapSelection(QPlainTextEdit *edit, const QString &mark, const QString &placeholder){
    QTextCursor cursor = edit->textCursor();
    QString selected = cursor.selectedText();
    selected.replace(QChar::ParagraphSeparator, QLatin1Char('\n'));
    if(selected.isEmpty()){
        cursor.insertText(mark + placeholder + mark);
        cursor.movePosition(QTextCursor::Left, QTextCursor::MoveAnchor, static_cast<int>(mark.size()));
        cursor.movePosition(QTextCursor::Left, QTextCursor::KeepAnchor, static_cast<int>(placeholder.size()));
        edit->setTextCursor(cursor);
    }
    else cursor.insertText(mark + selected + mark);
    edit->setFocus();
}

void prefixLines(QPlainTextEdit *edit, const QString &prefix){
    QTextCursor cursor = edit->textCursor();
    QTextDocument *document = edit->document();
    const int first = document->findBlock(cursor.selectionStart()).blockNumber();
    const int last = document->findBlock(cursor.selectionEnd()).blockNumber();
    cursor.beginEditBlock();
    for(int number = first; number <= last; ++number){
        QTextCursor lineStart(document->findBlockByNumber(number));
        lineStart.insertText(prefix);
    }
    cursor.endEditBlock();
    edit->setFocus();
}

QString matrixTypeName(int type){
    if(type < 0 || type > 3) return QString();
    return QString::fromUtf8(PCCalc::mTypesNames[type + 1]);
}

QWidget *makeMatrixGrid(const PCMatrix &matrix, QWidget *parent){
    auto *grid = new QWidget(parent);
    grid->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto *layout = new QGridLayout(grid);
    layout->setContentsMargins(0, 4, 0, 0);
    layout->setHorizontalSpacing(14);
    layout->setVerticalSpacing(3);

    auto cell = [grid](int value, const char *name){
        auto *label = new QLabel(QString::number(value), grid);
        label->setObjectName(QLatin1String(name));
        label->setAlignment(Qt::AlignCenter);
        label->setMinimumWidth(18);
        label->setAttribute(Qt::WA_TransparentForMouseEvents);
        return label;
    };

    const int n = static_cast<int>(matrix.size());
    const PCPitches &x = matrix.getX();
    const PCPitches &y = matrix.getY();
    const PCMatrixData &data = matrix.getMatrixData();
    for(int i = 0; i < n; ++i){
        layout->addWidget(cell(x[i], "matrixCaption"), 0, i + 1);
        layout->addWidget(cell(y[i], "matrixCaption"), i + 1, 0);
        for(int j = 0; j < n; ++j)
            layout->addWidget(cell(data[static_cast<size_t>(i)][static_cast<size_t>(j)], "matrixCell"), i + 1, j + 1);
    }
    return grid;
}

bool scrollByWheel(QWidget *from, QWheelEvent *event){
    QScrollArea *area = nullptr;
    for(QWidget *w = from; w && !area; w = w->parentWidget())
        area = qobject_cast<QScrollArea *>(w);
    if(!area) return false;
    QScrollBar *bar = area->verticalScrollBar();
    if(bar->maximum() <= bar->minimum()) return false;
    const int delta = !event->pixelDelta().isNull() ? -event->pixelDelta().y()
                                                    : -event->angleDelta().y() / 2;
    if(delta == 0) return false;
    bar->setValue(bar->value() + delta);
    return true;
}

void revealWhenLaidOut(QScrollArea *scroll, QWidget *widget){
    QPointer<QWidget> target(widget);
    auto reveal = [scroll, target]{
        if(!target) return;
        if(QLayout *layout = scroll->widget()->layout()) layout->activate();
        scroll->ensureWidgetVisible(target, 0, 12);
    };
    reveal();
    auto connection = std::make_shared<QMetaObject::Connection>();
    *connection = QObject::connect(scroll->verticalScrollBar(), &QScrollBar::rangeChanged, scroll,
                                   [scroll, reveal, connection]{
        QObject::disconnect(*connection);
        QTimer::singleShot(0, scroll, reveal);
    });
    QTimer::singleShot(150, scroll, [connection]{ QObject::disconnect(*connection); });
}

class ScrollContent : public QWidget {
public:
    explicit ScrollContent(QWidget *parent = nullptr) : QWidget(parent){}

protected:
    void wheelEvent(QWheelEvent *event) override {
        if(scrollByWheel(this, event)) event->accept();
        else QWidget::wheelEvent(event);
    }
};

class PlainPasteEdit : public QPlainTextEdit {
public:
    explicit PlainPasteEdit(QWidget *parent = nullptr) : QPlainTextEdit(parent){}

protected:
    bool canInsertFromMimeData(const QMimeData *source) const override {
        return source && source->hasText();
    }

    void insertFromMimeData(const QMimeData *source) override {
        if(!source || !source->hasText()) return;
        const QString text = source->text();
        if(text.isEmpty()) return;
        insertPlainText(text);
    }
};

class BlockCard : public QFrame {
public:
    std::function<void()> onActivate;
    std::function<void(BlockCard *, const QPoint &)> onDragStart;
    std::function<void(BlockCard *, const QPoint &)> onDragMove;
    std::function<void(BlockCard *, const QPoint &)> onDragEnd;

    explicit BlockCard(QWidget *parent = nullptr) : QFrame(parent){
        setObjectName(QStringLiteral("analysisCard"));
    }

    void setActions(QWidget *actions){
        m_actions = actions;
        m_actions->hide();
        placeActions();
    }

protected:
    void enterEvent(QEnterEvent *event) override {
        if(m_actions && !m_dragging){
            m_actions->show();
            m_actions->raise();
        }
        QFrame::enterEvent(event);
    }

    void leaveEvent(QEvent *event) override {
        if(m_actions) m_actions->hide();
        QFrame::leaveEvent(event);
    }

    void resizeEvent(QResizeEvent *event) override {
        QFrame::resizeEvent(event);
        placeActions();
    }

    void wheelEvent(QWheelEvent *event) override {
        if(scrollByWheel(this, event)) event->accept();
        else QFrame::wheelEvent(event);
    }

    void mousePressEvent(QMouseEvent *event) override {
        if(event->button() == Qt::LeftButton){
            m_press = event->position().toPoint();
            m_pressed = true;
            event->accept();
            return;
        }
        QFrame::mousePressEvent(event);
    }

    void mouseMoveEvent(QMouseEvent *event) override {
        if(!m_pressed || !(event->buttons() & Qt::LeftButton) || !onDragStart){
            QFrame::mouseMoveEvent(event);
            return;
        }
        const QPoint position = event->position().toPoint();
        if(!m_dragging){
            if((position - m_press).manhattanLength() < QApplication::startDragDistance()) return;
            m_dragging = true;
            if(m_actions) m_actions->hide();
            onDragStart(this, m_press);
        }
        if(onDragMove) onDragMove(this, position);
    }

    void mouseReleaseEvent(QMouseEvent *event) override {
        const bool wasDragging = m_dragging;
        m_pressed = false;
        m_dragging = false;
        if(wasDragging){
            if(onDragEnd) onDragEnd(this, event->position().toPoint());
            event->accept();
            return;
        }
        QFrame::mouseReleaseEvent(event);
    }

    void mouseDoubleClickEvent(QMouseEvent *event) override {
        m_pressed = false;
        if(event->button() == Qt::LeftButton && onActivate) onActivate();
    }

private:
    void placeActions(){
        if(!m_actions) return;
        m_actions->adjustSize();
        m_actions->move(std::max(0, width() - m_actions->width() - kActionsInset), kActionsInset);
    }

    QWidget *m_actions = nullptr;
    QPoint m_press;
    bool m_pressed = false;
    bool m_dragging = false;
};

struct ActionDef {
    const char *glyph;
    QString tip;
    std::function<void()> run;
    bool danger;
};

void attachCardActions(BlockCard *card, const std::vector<ActionDef> &defs){
    auto *actions = new QWidget(card);
    actions->setObjectName(QStringLiteral("analysisActions"));
    actions->setAttribute(Qt::WA_StyledBackground, true);
    auto *layout = new QHBoxLayout(actions);
    layout->setContentsMargins(3, 3, 3, 3);
    layout->setSpacing(kActionSpacing);
    for(const ActionDef &def : defs){
        auto *button = new QToolButton(actions);
        button->setText(QString::fromUtf8(def.glyph));
        button->setToolTip(def.tip);
        button->setObjectName(def.danger ? QStringLiteral("dangerActionButton") : QStringLiteral("actionButton"));
        button->setFixedSize(kActionSize, kActionSize);
        button->setCursor(Qt::PointingHandCursor);
        button->setFocusPolicy(Qt::NoFocus);
        QObject::connect(button, &QToolButton::clicked, button, [run = def.run]{ run(); });
        layout->addWidget(button);
    }
    card->setActions(actions);
}
}

class AnalysisCanvas : public QWidget {
public:
    std::function<void(int)> onAddText;
    std::function<void(int)> onAddMatrix;

    explicit AnalysisCanvas(QWidget *parent = nullptr) : QWidget(parent){
        setObjectName(QStringLiteral("analysisContainer"));
        m_layout = new QVBoxLayout(this);
        m_layout->setContentsMargins(kCardMargin, kCardMargin, kCardMargin, kCardMargin);
        m_layout->setSpacing(kCardSpacing);
        m_hint = makeHint(tr("Полотно пусто. Перетащите сюда блоки из списка справа, "
                             "дважды щёлкните по блоку в списке или по самому полотну, чтобы добавить текст."));
        m_hint->setAlignment(Qt::AlignCenter);
        m_addButton = new QPushButton(tr("＋ Добавить текст"), this);
        m_addButton->setProperty("secondary", true);
        m_addButton->setCursor(Qt::PointingHandCursor);
        m_addMatrixButton = new QPushButton(tr("＋ Добавить матрицу"), this);
        m_addMatrixButton->setProperty("secondary", true);
        m_addMatrixButton->setCursor(Qt::PointingHandCursor);
        auto *buttons = new QHBoxLayout;
        buttons->setContentsMargins(0, 0, 0, 0);
        buttons->setSpacing(8);
        buttons->addWidget(m_addButton);
        buttons->addWidget(m_addMatrixButton);
        buttons->addStretch(1);
        m_layout->addWidget(m_hint);
        m_layout->addLayout(buttons);
        m_layout->addStretch(1);
        connect(m_addButton, &QPushButton::clicked, this, [this]{
            if(onAddText) onAddText(cardCount());
        });
        connect(m_addMatrixButton, &QPushButton::clicked, this, [this]{
            if(onAddMatrix) onAddMatrix(cardCount());
        });
    }

    int cardCount() const{ return static_cast<int>(m_cards.size()); }

    void clearCards(){
        for(QWidget *card : m_cards){
            m_layout->removeWidget(card);
            card->hide();
            card->deleteLater();
        }
        m_cards.clear();
        m_hint->setVisible(true);
    }

    void addCard(QWidget *card){
        m_layout->insertWidget(static_cast<int>(m_cards.size()), card);
        m_cards.push_back(card);
        m_hint->setVisible(false);
    }

    int indexAt(int y) const{
        for(size_t i = 0; i < m_cards.size(); ++i)
            if(y < m_cards[i]->geometry().center().y()) return static_cast<int>(i);
        return cardCount();
    }

    void setDropIndex(int index){
        if(index == m_dropIndex) return;
        m_dropIndex = index;
        update();
    }

protected:
    void wheelEvent(QWheelEvent *event) override {
        if(scrollByWheel(this, event)) event->accept();
        else QWidget::wheelEvent(event);
    }

    void mouseDoubleClickEvent(QMouseEvent *event) override {
        if(event->button() == Qt::LeftButton && onAddText) onAddText(indexAt(event->position().toPoint().y()));
    }

    void paintEvent(QPaintEvent *) override {
        if(m_dropIndex < 0) return;
        int y = kCardMargin;
        if(!m_cards.empty()){
            if(m_dropIndex < cardCount()) y = m_cards[static_cast<size_t>(m_dropIndex)]->geometry().top() - kCardSpacing / 2;
            else y = m_cards.back()->geometry().bottom() + kCardSpacing / 2;
        }
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(QStringLiteral("#6c8cff")));
        p.drawRoundedRect(QRectF(kCardMargin, y - 1.5, width() - 2 * kCardMargin, 3), 1.5, 1.5);
    }

private:
    QVBoxLayout *m_layout = nullptr;
    QLabel *m_hint = nullptr;
    QPushButton *m_addButton = nullptr;
    QPushButton *m_addMatrixButton = nullptr;
    std::vector<QWidget *> m_cards;
    int m_dropIndex = -1;
};

AnalysisPanel::AnalysisPanel(QWidget *parent)
    : QWidget(parent)
{
    setStyleSheet(QString::fromLatin1(kPanelStyle));

    auto *root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(kPanelSpacing);

    auto *canvasSurface = new QFrame(this);
    canvasSurface->setObjectName(QStringLiteral("analysisSurface"));
    auto *canvasLayout = new QVBoxLayout(canvasSurface);
    canvasLayout->setContentsMargins(kSurfaceMargin, kSurfaceMargin, kSurfaceMargin, kSurfaceMargin);
    m_messageLabel = new QLabel(canvasSurface);
    m_messageLabel->setObjectName(QStringLiteral("analysisError"));
    m_messageLabel->setWordWrap(true);
    m_messageLabel->hide();
    canvasLayout->addWidget(m_messageLabel);
    m_messageTimer = new QTimer(this);
    m_messageTimer->setSingleShot(true);
    m_messageTimer->setInterval(4000);
    connect(m_messageTimer, &QTimer::timeout, m_messageLabel, &QWidget::hide);
    QScrollArea *canvasScroll = makeScroll(canvasSurface);
    m_canvasSurface = canvasSurface;
    m_canvasScroll = canvasScroll;
    m_canvas = new AnalysisCanvas;
    canvasScroll->setWidget(m_canvas);
    m_canvas->setAutoFillBackground(false);
    canvasLayout->addWidget(canvasScroll);
    m_canvas->onAddText = [this](int index){ addTextOnCanvas(index); };
    m_canvas->onAddMatrix = [this](int index){ addMatrixOnCanvas(index); };

    auto *paletteSurface = new QFrame(this);
    paletteSurface->setObjectName(QStringLiteral("analysisSurface"));
    m_paletteSurface = paletteSurface;
    paletteSurface->setMinimumWidth(kPaletteMinWidth);
    paletteSurface->setMaximumWidth(kPaletteMaxWidth);
    auto *paletteOuter = new QVBoxLayout(paletteSurface);
    paletteOuter->setContentsMargins(kSurfaceMargin, kSurfaceMargin, kSurfaceMargin, kSurfaceMargin);
    QScrollArea *paletteScroll = makeScroll(paletteSurface);
    auto *container = new ScrollContent;
    container->setObjectName(QStringLiteral("analysisContainer"));
    auto *paletteLayout = new QVBoxLayout(container);
    paletteLayout->setContentsMargins(6, 6, 6, 6);
    paletteLayout->setSpacing(8);

    auto *resultsTitle = new QLabel(tr("Результаты"), container);
    resultsTitle->setObjectName(QStringLiteral("analysisSection"));
    paletteLayout->addWidget(resultsTitle);
    m_resultsLayout = new QVBoxLayout;
    m_resultsLayout->setSpacing(8);
    paletteLayout->addLayout(m_resultsLayout);

    auto *textsHeader = new QHBoxLayout;
    auto *textsTitle = new QLabel(tr("Текст"), container);
    textsTitle->setObjectName(QStringLiteral("analysisSection"));
    auto *addText = new QPushButton(tr("＋ блок"), container);
    addText->setProperty("secondary", true);
    addText->setCursor(Qt::PointingHandCursor);
    addText->setToolTip(tr("Создать текстовый блок"));
    textsHeader->addWidget(textsTitle);
    textsHeader->addStretch(1);
    textsHeader->addWidget(addText);
    paletteLayout->addSpacing(6);
    paletteLayout->addLayout(textsHeader);
    m_textsLayout = new QVBoxLayout;
    m_textsLayout->setSpacing(8);
    paletteLayout->addLayout(m_textsLayout);

    auto *matrixTitle = new QLabel(tr("Матрица"), container);
    matrixTitle->setObjectName(QStringLiteral("analysisSection"));
    auto *addMatrix = new QPushButton(tr("＋ из калькулятора"), container);
    addMatrix->setProperty("secondary", true);
    addMatrix->setCursor(Qt::PointingHandCursor);
    addMatrix->setToolTip(tr("Добавить на полотно матрицу текущего ряда"));
    paletteLayout->addSpacing(6);
    paletteLayout->addWidget(matrixTitle);
    paletteLayout->addWidget(addMatrix, 0, Qt::AlignLeft);
    paletteLayout->addStretch(1);

    paletteScroll->setWidget(container);
    container->setAutoFillBackground(false);
    paletteOuter->addWidget(paletteScroll);

    root->addWidget(canvasSurface, 3);
    root->addWidget(paletteSurface, 1);

    connect(addText, &QPushButton::clicked, this, [this]{
        addTextOnCanvas(static_cast<int>(m_state.canvas.size()));
    });
    connect(addMatrix, &QPushButton::clicked, this, [this]{
        addMatrixOnCanvas(static_cast<int>(m_state.canvas.size()));
    });

    rebuild();
}

void AnalysisPanel::setData(const AnalysisState &state, const std::vector<PCResult> &results){
    const int pending = m_pendingTextId;
    const int pendingCanvas = m_pendingCanvasIndex;
    const int pendingMatrix = m_pendingMatrixIndex;
    m_pendingTextId = -1;
    m_pendingCanvasIndex = -1;
    m_pendingMatrixIndex = -1;

    const QString signature = makeSignature(state, results);
    if(signature == m_signature) return;
    const bool grew = state.canvas.size() == m_state.canvas.size() + 1;
    m_signature = signature;
    m_state = state;
    m_results = results;

    std::set<int> alive;
    for(const AnalysisItem &item : m_state.canvas)
        if(item.type == AnalysisItem::Type::Matrix) alive.insert(item.refId);
    for(auto it = m_expandedMatrices.begin(); it != m_expandedMatrices.end();)
        it = alive.count(*it) ? std::next(it) : m_expandedMatrices.erase(it);

    m_revealCanvasIndex = -1;
    if(grew && pendingMatrix >= 0 && pendingMatrix < static_cast<int>(m_state.canvas.size())
       && m_state.canvas[static_cast<size_t>(pendingMatrix)].type == AnalysisItem::Type::Matrix){
        m_revealCanvasIndex = pendingMatrix;
        if(AppSettings::expandMatrices())
            m_expandedMatrices.insert(m_state.canvas[static_cast<size_t>(pendingMatrix)].refId);
    }

    if(pending >= 0 && findText(pending)){
        m_editId = pending;
        m_editCanvasIndex = pendingCanvas;
        m_draft.clear();
        m_editFocusPending = true;
    }
    rebuild();
}

const PCResult *AnalysisPanel::findResult(int id) const{
    for(const PCResult &result : m_results)
        if(result.getId() == id) return &result;
    return nullptr;
}

const AnalysisTextBlock *AnalysisPanel::findText(int id) const{
    for(const AnalysisTextBlock &block : m_state.texts)
        if(block.id == id) return &block;
    return nullptr;
}

void AnalysisPanel::rebuild(){
    cancelDrag();
    m_editConsumed = false;
    rebuildPalette();
    rebuildCanvas();
    if(m_editId >= 0 && !m_editConsumed && m_editCanvasIndex >= 0 && findText(m_editId)){
        m_editCanvasIndex = -1;
        rebuildCanvas();
    }
    if(m_editId >= 0 && !m_editConsumed) m_editId = -1;
}

void AnalysisPanel::rebuildPalette(){
    clearLayout(m_resultsLayout);
    clearLayout(m_textsLayout);

    if(m_results.empty())
        m_resultsLayout->addWidget(makeHint(tr("Результатов пока нет. Запишите результат в калькуляторе.")));
    for(const PCResult &result : m_results)
        m_resultsLayout->addWidget(buildResultCard(result, false, -1));

    if(m_state.texts.empty())
        m_textsLayout->addWidget(makeHint(tr("Текстовых блоков пока нет.")));
    for(const AnalysisTextBlock &block : m_state.texts)
        m_textsLayout->addWidget(buildTextCard(block, false, -1));
}

void AnalysisPanel::rebuildCanvas(){
    m_canvas->clearCards();
    QWidget *revealCard = nullptr;
    for(size_t i = 0; i < m_state.canvas.size(); ++i){
        const AnalysisItem &item = m_state.canvas[i];
        const int index = static_cast<int>(i);
        QWidget *card = nullptr;
        if(item.type == AnalysisItem::Type::Result){
            if(const PCResult *result = findResult(item.refId)) card = buildResultCard(*result, true, index);
        }
        else if(item.type == AnalysisItem::Type::Matrix)
            card = buildMatrixCard(item, index);
        else if(const AnalysisTextBlock *block = findText(item.refId))
            card = buildTextCard(*block, true, index);
        if(!card) card = buildMissingCard(item, index);
        m_canvas->addCard(card);
        if(index == m_revealCanvasIndex) revealCard = card;
    }
    if(m_editId >= 0 && m_editCanvasIndex < 0)
        if(const AnalysisTextBlock *block = findText(m_editId))
            m_canvas->addCard(buildTextCard(*block, true, -1));
    if(revealCard){
        m_revealCanvasIndex = -1;
        revealWhenLaidOut(m_canvasScroll, revealCard);
    }
}

void AnalysisPanel::showMessage(const QString &text){
    m_messageLabel->setText(text);
    m_messageLabel->show();
    m_messageTimer->start();
}

void AnalysisPanel::addMatrixOnCanvas(int index){
    m_pendingMatrixIndex = std::clamp(index, 0, static_cast<int>(m_state.canvas.size()));
    emit addMatrixRequested(m_pendingMatrixIndex);
}

void AnalysisPanel::toggleMatrix(int id){
    if(m_expandedMatrices.erase(id) == 0) m_expandedMatrices.insert(id);
    const int scroll = m_canvasScroll->verticalScrollBar()->value();
    rebuildCanvas();
    auto restore = [this, scroll]{ m_canvasScroll->verticalScrollBar()->setValue(scroll); };
    QTimer::singleShot(0, this, restore);
    QTimer::singleShot(50, this, restore);
}

QWidget *AnalysisPanel::buildMatrixCard(const AnalysisItem &item, int canvasIndex){
    auto *card = new BlockCard;
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(kCardMargin, 8, kCardMargin, 8);
    layout->setSpacing(2);

    const int id = item.refId;
    const bool expanded = m_expandedMatrices.count(id) > 0;
    PCPitches pitches(item.pcs);
    const PCPitches normalForm = pitches.normalize();

    auto *normal = makeLabel(QString::fromStdString(normalForm.toString()), "canvasNormalFormLabel", card);
    ignoreWidth(normal);
    auto *indicator = makeLabel(expanded ? QStringLiteral("\u25BE") : QStringLiteral("\u25B8"), "matrixToggle", card);
    indicator->setWordWrap(false);
    auto *top = new QHBoxLayout;
    top->setContentsMargins(0, 0, 0, 0);
    top->addWidget(normal, 1);
    top->addWidget(indicator);
    layout->addLayout(top);

    auto *type = makeLabel(matrixTypeName(item.matrixType), "detailLabel", card);
    ignoreWidth(type);
    layout->addWidget(type);

    if(expanded){
        PCMatrix matrix;
        matrix.setType(static_cast<PCCalc::MatrixType>(item.matrixType));
        matrix.calculate(pitches);
        if(matrix.size() > 0){
            layout->addSpacing(4);
            layout->addWidget(makeMatrixGrid(matrix, card), 0, Qt::AlignLeft);
        }
    }

    const auto toggle = [this, id]{ toggleMatrix(id); };
    card->onActivate = toggle;
    attachDrag(card, true, AnalysisItem(), canvasIndex);
    attachCardActions(card, {
        {expanded ? "\u25B4" : "\u25BE", expanded ? tr("Свернуть") : tr("Развернуть"), toggle, false},
        {"\u2715", tr("Убрать с полотна"), [this, canvasIndex]{ emit removeItemRequested(canvasIndex); }, true}});
    return card;
}

void AnalysisPanel::addTextOnCanvas(int index){
    m_pendingTextId = m_state.nextTextId;
    m_pendingCanvasIndex = std::clamp(index, 0, static_cast<int>(m_state.canvas.size()));
    emit addTextOnCanvasRequested(m_pendingCanvasIndex);
}

void AnalysisPanel::attachDrag(QWidget *widget, bool fromCanvas, const AnalysisItem &item, int canvasIndex){
    auto *card = static_cast<BlockCard *>(widget);
    card->onDragStart = [this, fromCanvas, item, canvasIndex](BlockCard *source, const QPoint &hotspot){
        beginDrag(source, hotspot, fromCanvas, item, canvasIndex);
    };
    card->onDragMove = [this](BlockCard *source, const QPoint &position){ moveDrag(source, position); };
    card->onDragEnd = [this](BlockCard *source, const QPoint &position){ endDrag(source, position); };
}

void AnalysisPanel::beginDrag(QWidget *card, const QPoint &hotspot, bool fromCanvas, const AnalysisItem &item, int canvasIndex){
    cancelDrag();
    m_dragActive = true;
    m_dragFromCanvas = fromCanvas;
    m_dragItem = item;
    m_dragCanvasIndex = canvasIndex;
    m_dragHotspot = hotspot;

    const QPixmap source = card->grab();
    QPixmap faded(source.size());
    faded.setDevicePixelRatio(source.devicePixelRatio());
    faded.fill(Qt::transparent);
    {
        QPainter painter(&faded);
        painter.setOpacity(0.75);
        painter.drawPixmap(0, 0, source);
    }
    m_dragGhost = new QLabel(this);
    m_dragGhost->setPixmap(faded);
    m_dragGhost->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_dragGhost->adjustSize();
    m_dragGhost->move(card->mapTo(this, hotspot) - hotspot);
    m_dragGhost->show();
    m_dragGhost->raise();
}

void AnalysisPanel::moveDrag(QWidget *card, const QPoint &position){
    if(!m_dragActive) return;
    const QPoint panelPosition = card->mapTo(this, position);
    m_dragGhost->move(panelPosition - m_dragHotspot);
    updateDropTarget(panelPosition);
}

void AnalysisPanel::updateDropTarget(const QPoint &panelPosition){
    if(!m_canvasSurface->geometry().contains(panelPosition)){
        m_canvas->setDropIndex(-1);
        return;
    }
    m_canvas->setDropIndex(m_canvas->indexAt(m_canvas->mapFrom(this, panelPosition).y()));

    QWidget *viewport = m_canvasScroll->viewport();
    const int y = viewport->mapFrom(this, panelPosition).y();
    QScrollBar *bar = m_canvasScroll->verticalScrollBar();
    if(y < kEdgeScroll) bar->setValue(bar->value() - kScrollStep);
    else if(y > viewport->height() - kEdgeScroll) bar->setValue(bar->value() + kScrollStep);
}

void AnalysisPanel::endDrag(QWidget *card, const QPoint &position){
    if(!m_dragActive) return;
    const QPoint panelPosition = card->mapTo(this, position);
    const bool fromCanvas = m_dragFromCanvas;
    const AnalysisItem item = m_dragItem;
    const int canvasIndex = m_dragCanvasIndex;
    const int index = std::min(m_canvas->indexAt(m_canvas->mapFrom(this, panelPosition).y()),
                               static_cast<int>(m_state.canvas.size()));
    const bool overCanvas = m_canvasSurface->geometry().contains(panelPosition);
    const bool overPalette = m_paletteSurface->geometry().contains(panelPosition);
    cancelDrag();

    if(overCanvas){
        if(fromCanvas) emit moveItemRequested(canvasIndex, index > canvasIndex ? index - 1 : index);
        else emit placeRequested(item, index);
    }
    else if(overPalette && fromCanvas) emit removeItemRequested(canvasIndex);
}

void AnalysisPanel::cancelDrag(){
    m_dragActive = false;
    if(m_dragGhost){
        m_dragGhost->hide();
        m_dragGhost->deleteLater();
        m_dragGhost = nullptr;
    }
    if(m_canvas) m_canvas->setDropIndex(-1);
}

void AnalysisPanel::placeAtEnd(const AnalysisItem &item){
    emit placeRequested(item, static_cast<int>(m_state.canvas.size()));
}

QWidget *AnalysisPanel::buildResultCard(const PCResult &result, bool onCanvas, int canvasIndex){
    auto *card = new BlockCard;
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(kCardMargin, 10, kCardMargin, 10);
    layout->setSpacing(2);

    auto *normal = makeLabel(QString::fromStdString(result.getNormalForm()),
                             onCanvas ? "canvasNormalFormLabel" : "normalFormLabel", card);
    auto *forte = makeLabel(QString::fromStdString(result.getForteNumber()), "forteLabel", card);
    auto *prime = makeLabel(QString::fromStdString(result.getPrimeForm()), "detailLabel", card);
    auto *vector = makeLabel(QString::fromStdString(result.getVector()), "detailLabel", card);

    if(onCanvas){
        layout->setContentsMargins(kCardMargin, 8, kCardMargin, 8);
        prime->setText(tr("Простая форма: %1").arg(prime->text()));
        vector->setText(tr("Вектор: %1").arg(vector->text()));
        for(QLabel *label : {forte, prime, vector}) label->setWordWrap(false);
        for(QLabel *label : {normal, prime}) ignoreWidth(label);

        auto *top = new QHBoxLayout;
        top->setContentsMargins(0, 0, 0, 0);
        top->addWidget(normal, 1);
        top->addWidget(forte);

        auto *bottom = new QHBoxLayout;
        bottom->setContentsMargins(0, 0, 0, 0);
        bottom->addWidget(prime, 1);
        bottom->addWidget(vector);

        layout->addLayout(top);
        layout->addLayout(bottom);
    }
    else{
        for(QLabel *label : {normal, forte, prime, vector}) ignoreWidth(label);
        layout->addWidget(normal);
        layout->addWidget(forte);
        layout->addWidget(prime);
        layout->addWidget(vector);
    }

    if(onCanvas && !result.getDesription().empty()){
        auto *description = makeLabel(QString::fromStdString(result.getDesription()), "descriptionLabel", card);
        description->setTextFormat(Qt::PlainText);
        description->setWordWrap(true);
        ignoreWidth(description);
        layout->addSpacing(4);
        layout->addWidget(description);
    }

    const int id = result.getId();
    if(onCanvas){
        attachDrag(card, true, AnalysisItem(), canvasIndex);
        attachCardActions(card, {{"\u2715", tr("Убрать с полотна"),
                           [this, canvasIndex]{ emit removeItemRequested(canvasIndex); }, true}});
    }
    else{
        const AnalysisItem item = makeItem(AnalysisItem::Type::Result, id);
        attachDrag(card, false, item, -1);
        card->onActivate = [this, item]{ placeAtEnd(item); };
        attachCardActions(card, {{"\u2192", tr("Добавить на полотно"), [this, item]{ placeAtEnd(item); }, false}});
    }
    return card;
}

QWidget *AnalysisPanel::buildTextCard(const AnalysisTextBlock &block, bool onCanvas, int canvasIndex){
    auto *card = new BlockCard;
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(kCardMargin, 10, kCardMargin, 10);
    layout->setSpacing(0);

    const int id = block.id;
    if(onCanvas && isEditingHere(id, canvasIndex)){
        card->setProperty("editing", true);
        layout->addWidget(buildEditor(id));
        m_editConsumed = true;
        return card;
    }

    auto *label = makeLabel(QString(), "analysisHint", card);
    label->setWordWrap(true);
    if(block.text.empty()){
        label->setTextFormat(Qt::PlainText);
        label->setText(tr("Пустой текстовый блок"));
    }
    else{
        label->setObjectName(QString());
        label->setTextFormat(Qt::MarkdownText);
        label->setText(QString::fromStdString(block.text));
    }
    ignoreWidth(label);
    layout->addWidget(label);

    const auto edit = [this, id, onCanvas, canvasIndex]{ startEditing(id, onCanvas ? canvasIndex : firstPlacement(id)); };
    if(onCanvas){
        attachDrag(card, true, AnalysisItem(), canvasIndex);
        card->onActivate = edit;
        attachCardActions(card, {
            {"\u270E", tr("Редактировать"), edit, false},
            {"\u2715", tr("Убрать с полотна"), [this, canvasIndex]{ emit removeItemRequested(canvasIndex); }, true}});
    }
    else{
        const AnalysisItem item = makeItem(AnalysisItem::Type::Text, id);
        attachDrag(card, false, item, -1);
        card->onActivate = [this, item]{ placeAtEnd(item); };
        attachCardActions(card, {
            {"\u270E", tr("Редактировать"), edit, false},
            {"\u2192", tr("Добавить на полотно"), [this, item]{ placeAtEnd(item); }, false},
            {"\u2715", tr("Удалить блок"), [this, id]{ emit deleteTextRequested(id); }, true}});
    }
    return card;
}

QWidget *AnalysisPanel::buildMissingCard(const AnalysisItem &item, int canvasIndex){
    auto *card = new BlockCard;
    card->setProperty("missing", true);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(kCardMargin, 10, kCardMargin, 10);
    auto *label = makeLabel(item.type == AnalysisItem::Type::Result ? tr("Результат удалён")
                                                                    : tr("Текстовый блок удалён"),
                            "analysisHint", card);
    layout->addWidget(label);
    attachDrag(card, true, AnalysisItem(), canvasIndex);
    attachCardActions(card, {{"\u2715", tr("Убрать с полотна"),
                       [this, canvasIndex]{ emit removeItemRequested(canvasIndex); }, true}});
    return card;
}

QWidget *AnalysisPanel::buildEditor(int id){
    auto *box = new QWidget;
    auto *layout = new QVBoxLayout(box);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);

    auto *edit = new PlainPasteEdit(box);
    edit->setPlainText(m_draft);
    edit->setMinimumHeight(kEditorMinHeight);
    edit->setTabChangesFocus(true);
    edit->setAcceptDrops(false);
    edit->viewport()->setAcceptDrops(false);
    edit->setPlaceholderText(tr("Текст в формате Markdown. Ctrl+Enter — сохранить"));

    auto *tools = new QHBoxLayout;
    tools->setSpacing(4);
    struct Tool { const char *text; QString tip; std::function<void()> run; const char *style; };
    const std::vector<Tool> defs = {
        {"B",  tr("Жирный"),     [edit]{ wrapSelection(edit, QStringLiteral("**"), tr("текст")); }, "font-weight: 700;"},
        {"I",  tr("Курсив"),     [edit]{ wrapSelection(edit, QStringLiteral("*"), tr("текст")); }, "font-style: italic;"},
        {"H",  tr("Заголовок"),  [edit]{ prefixLines(edit, QStringLiteral("## ")); }, ""},
        {"\u2022", tr("Список"), [edit]{ prefixLines(edit, QStringLiteral("- ")); }, ""},
        {"<>", tr("Код"),        [edit]{ wrapSelection(edit, QStringLiteral("`"), tr("код")); }, ""}};
    for(const Tool &tool : defs){
        auto *button = new QPushButton(QString::fromUtf8(tool.text), box);
        button->setProperty("secondary", true);
        button->setToolTip(tool.tip);
        button->setCursor(Qt::PointingHandCursor);
        button->setFocusPolicy(Qt::NoFocus);
        button->setFixedSize(kToolSide, kToolSide);
        button->setStyleSheet(QStringLiteral("padding: 0px; font-size: 9pt; %1").arg(QLatin1String(tool.style)));
        connect(button, &QPushButton::clicked, button, [run = tool.run]{ run(); });
        tools->addWidget(button);
    }
    tools->addStretch(1);

    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(6);
    buttons->addStretch(1);
    auto *cancel = new QPushButton(tr("Отмена"), box);
    cancel->setProperty("secondary", true);
    auto *save = new QPushButton(tr("Сохранить"), box);
    save->setProperty("primary", true);
    for(QPushButton *button : {cancel, save}) button->setCursor(Qt::PointingHandCursor);
    buttons->addWidget(cancel);
    buttons->addWidget(save);

    layout->addLayout(tools);
    layout->addWidget(edit);
    layout->addLayout(buttons);

    connect(edit, &QPlainTextEdit::textChanged, this, [this, edit]{ m_draft = edit->toPlainText(); });
    connect(cancel, &QPushButton::clicked, this, &AnalysisPanel::cancelEditing);
    connect(save, &QPushButton::clicked, this, &AnalysisPanel::saveEditing);
    auto *shortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Return), edit);
    shortcut->setContext(Qt::WidgetShortcut);
    connect(shortcut, &QShortcut::activated, this, &AnalysisPanel::saveEditing);

    if(m_editFocusPending){
        m_editFocusPending = false;
        QTimer::singleShot(0, edit, [this, edit, box]{
            edit->setFocus();
            edit->moveCursor(QTextCursor::End);
            revealWhenLaidOut(m_canvasScroll, box);
        });
    }
    Q_UNUSED(id)
    return box;
}

bool AnalysisPanel::isEditingHere(int id, int canvasIndex) const{
    return m_editId == id && m_editCanvasIndex == canvasIndex;
}

int AnalysisPanel::firstPlacement(int id) const{
    for(size_t i = 0; i < m_state.canvas.size(); ++i)
        if(m_state.canvas[i].type == AnalysisItem::Type::Text && m_state.canvas[i].refId == id)
            return static_cast<int>(i);
    return -1;
}

void AnalysisPanel::startEditing(int id, int canvasIndex){
    const AnalysisTextBlock *block = findText(id);
    if(!block) return;
    m_editId = id;
    m_editCanvasIndex = canvasIndex;
    m_draft = QString::fromStdString(block->text);
    m_editFocusPending = true;
    rebuild();
}

void AnalysisPanel::cancelEditing(){
    m_editId = -1;
    rebuild();
}

void AnalysisPanel::saveEditing(){
    if(m_editId < 0) return;
    const int id = m_editId;
    const PCString text = m_draft.toStdString();
    m_editId = -1;
    emit editTextRequested(id, text);
    rebuild();
}
