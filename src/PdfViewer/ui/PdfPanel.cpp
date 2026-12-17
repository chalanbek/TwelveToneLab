#include "PdfPanel.h"
#include "PdfPageView.h"
#include "PdfToolBar.h"

#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

namespace {
constexpr int kButtonSize = 28;
constexpr int kResetWidth = 56;
constexpr int kSpacing    = 8;
constexpr int kHintTimeMs = 3000;

QPushButton *makeButton(const QString &text, const QString &toolTip, int width, QWidget *parent){
    auto *button = new QPushButton(text, parent);
    button->setToolTip(toolTip);
    button->setFixedSize(width, kButtonSize);
    button->setCursor(Qt::PointingHandCursor);
    button->setStyleSheet(QStringLiteral("padding: 0px; font-size: 9pt;"));
    return button;
}
}

PdfPanel::PdfPanel(QWidget *parent)
    : QWidget(parent)
{
    m_view = new PdfPageView(this);
    m_toolBar = new PdfToolBar(this);

    m_hintLabel = new QLabel(this);
    m_hintLabel->setWordWrap(true);
    m_hintLabel->setStyleSheet(QStringLiteral("color: #ff7b7b;"));
    m_hintLabel->hide();
    m_hintTimer = new QTimer(this);
    m_hintTimer->setSingleShot(true);
    m_hintTimer->setInterval(kHintTimeMs);

    m_nameLabel = new QLabel(this);
    m_nameLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_pageLabel = new QLabel(this);

    m_zoomOutButton = makeButton(QStringLiteral("−"), tr("Уменьшить"), kButtonSize, this);
    m_zoomResetButton = makeButton(QString(), tr("По ширине панели"), kResetWidth, this);
    m_zoomInButton = makeButton(QStringLiteral("+"), tr("Увеличить"), kButtonSize, this);
    m_closeButton = makeButton(QStringLiteral("✕"), tr("Закрыть PDF"), kButtonSize, this);

    auto *header = new QHBoxLayout;
    header->setSpacing(kSpacing);
    header->addWidget(m_nameLabel, 1);
    header->addWidget(m_pageLabel);
    header->addWidget(m_zoomOutButton);
    header->addWidget(m_zoomResetButton);
    header->addWidget(m_zoomInButton);
    header->addWidget(m_closeButton);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(kSpacing);
    root->addLayout(header);
    auto *body = new QHBoxLayout;
    body->setSpacing(kSpacing);
    body->addWidget(m_view, 1);
    body->addWidget(m_toolBar);

    root->addWidget(m_hintLabel);
    root->addLayout(body, 1);

    connect(m_zoomOutButton, &QPushButton::clicked, m_view, &PdfPageView::zoomOut);
    connect(m_zoomResetButton, &QPushButton::clicked, m_view, &PdfPageView::resetZoom);
    connect(m_zoomInButton, &QPushButton::clicked, m_view, &PdfPageView::zoomIn);
    connect(m_closeButton, &QPushButton::clicked, this, &PdfPanel::closeRequested);
    connect(m_view, &PdfPageView::viewChanged, this, &PdfPanel::updateControls);
    connect(m_view, &PdfPageView::placementFailed, this, [this]{
        showHint(tr("Сначала задайте сет подходящего размера в калькуляторе"));
    });
    connect(m_view, &PdfPageView::annotationCreated, this, &PdfPanel::annotationCreated);
    connect(m_view, &PdfPageView::fileDropped, this, &PdfPanel::fileDropped);
    connect(m_toolBar, &PdfToolBar::styleRequested, this, &PdfPanel::styleRequested);
    connect(m_toolBar, &PdfToolBar::toolChanged, this, [this]{
        m_view->setTool(m_toolBar->tool());
        m_hintLabel->hide();
    });
    connect(m_hintTimer, &QTimer::timeout, m_hintLabel, &QWidget::hide);

    updateControls();
}

void PdfPanel::setState(const PdfState &state, const PdfStyle &style){
    const QString path = QString::fromStdString(state.path);
    if(path != m_path){
        m_path = path;
        m_hintLabel->hide();
        const bool loaded = !path.isEmpty() && m_view->load(path);
        if(!loaded){
            m_toolBar->reset();
            m_view->unload();
        }
        const QString name = loaded ? QFileInfo(path).fileName() : QString();
        m_nameLabel->setText(name);
        m_nameLabel->setToolTip(name);
        if(!loaded && !path.isEmpty())
            showOpenError(path);
    }

    std::vector<PdfAnnotation> annotations;
    for(const PdfMark &mark : state.marks) annotations.push_back(PdfAnnotation::fromMark(mark));
    m_view->setAnnotations(std::move(annotations));
    m_view->setColor(QColor::fromRgb(style.color));
    m_view->setLineWidth(style.lineWidth);
    m_view->setFontSize(style.fontSize);
    m_toolBar->setStyle(style);
}

void PdfPanel::updateControls(){
    const bool loaded = m_view->hasDocument();
    for(QWidget *widget : {static_cast<QWidget *>(m_pageLabel), static_cast<QWidget *>(m_zoomOutButton),
                           static_cast<QWidget *>(m_zoomResetButton), static_cast<QWidget *>(m_zoomInButton),
                           static_cast<QWidget *>(m_closeButton), static_cast<QWidget *>(m_toolBar)})
        widget->setVisible(loaded);
    if(!loaded) return;

    m_pageLabel->setText(QStringLiteral("%1 / %2").arg(m_view->currentPage() + 1).arg(m_view->pageCount()));
    m_zoomResetButton->setText(QStringLiteral("%1%").arg(qRound(m_view->zoom() * 100)));
}

void PdfPanel::setTextProvider(std::function<QString(PdfTool)> provider){
    m_view->setTextProvider(std::move(provider));
}

void PdfPanel::showHint(const QString &text){
    m_hintLabel->setText(text);
    m_hintLabel->show();
    m_hintTimer->start();
}

bool PdfPanel::handleKey(int key){
    return m_view->hasDocument() && m_toolBar->handleKey(key);
}

void PdfPanel::setShortcutsVisible(bool visible){
    m_toolBar->setShortcutsVisible(visible);
}

void PdfPanel::showOpenError(const QString &path){
    showHint(tr("Не удалось открыть «%1»").arg(QFileInfo(path).fileName()));
}
