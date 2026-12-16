#include "PdfPanel.h"
#include "PdfPageView.h"

#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
constexpr int kButtonSize = 28;
constexpr int kResetWidth = 56;
constexpr int kSpacing    = 8;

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
    root->addWidget(m_view, 1);

    connect(m_zoomOutButton, &QPushButton::clicked, m_view, &PdfPageView::zoomOut);
    connect(m_zoomResetButton, &QPushButton::clicked, m_view, &PdfPageView::resetZoom);
    connect(m_zoomInButton, &QPushButton::clicked, m_view, &PdfPageView::zoomIn);
    connect(m_closeButton, &QPushButton::clicked, this, &PdfPanel::unload);
    connect(m_view, &PdfPageView::viewChanged, this, &PdfPanel::updateControls);

    updateControls();
}

bool PdfPanel::load(const QString &path){
    if(!m_view->load(path)) return false;
    const QString name = QFileInfo(path).fileName();
    m_nameLabel->setText(name);
    m_nameLabel->setToolTip(name);
    return true;
}

void PdfPanel::unload(){
    m_nameLabel->clear();
    m_nameLabel->setToolTip(QString());
    m_view->unload();
}

void PdfPanel::updateControls(){
    const bool loaded = m_view->hasDocument();
    for(QWidget *widget : {static_cast<QWidget *>(m_pageLabel), static_cast<QWidget *>(m_zoomOutButton),
                           static_cast<QWidget *>(m_zoomResetButton), static_cast<QWidget *>(m_zoomInButton),
                           static_cast<QWidget *>(m_closeButton)})
        widget->setVisible(loaded);
    if(!loaded) return;

    m_pageLabel->setText(QStringLiteral("%1 / %2").arg(m_view->currentPage() + 1).arg(m_view->pageCount()));
    m_zoomResetButton->setText(QStringLiteral("%1%").arg(qRound(m_view->zoom() * 100)));
}
