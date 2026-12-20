#include "DocumentWorkspace.h"
#include "ui_DocumentWorkspace.h"

#include "MainLeftBlock.h"
#include "../../PcCalculator/ui/PCCalcWidget.h"
#include "../../PcCalculator/ui/ResultsPanel.h"
#include "PcCalculator/PCMatrixAction.h"
#include "core/AppSettings.h"
#include "PdfViewer/ui/PdfPageView.h"
#include "PdfViewer/ui/PdfPanel.h"
#include "MidiViewer/ui/MidiPanel.h"
#include "AnalysisViewer/ui/AnalysisPanel.h"

#include <QApplication>
#include <QFile>
#include <QKeyEvent>
#include <QLineEdit>
#include <QStringList>
#include <QStyle>
#include <algorithm>
#include <memory>
#include <utility>

namespace {
constexpr qint64 kMaxPdfSize  = 256 * 1024 * 1024;
constexpr qint64 kMaxMidiSize = 16 * 1024 * 1024;

PCBytesPtr readFile(const QString &path, qint64 limit){
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly)) return nullptr;
    const qint64 size = file.size();
    if(size <= 0 || size > limit) return nullptr;
    PCBytes bytes(static_cast<size_t>(size));
    if(file.read(reinterpret_cast<char *>(bytes.data()), size) != size) return nullptr;
    return std::make_shared<const PCBytes>(std::move(bytes));
}

QString annotationText(const PCContext &context, PdfTool tool){
    PCPitches pcs = context.getNormalForm();
    if(pcs.size() == 0) return QString();

    switch(tool){
    case PdfTool::NormalForm:
        return QString::fromStdString(pcs.toString());
    case PdfTool::PrimeForm:
        pcs.primalise();
        return QString::fromStdString(pcs.toString());
    case PdfTool::ForteNumber:
        if(!PCCalc::checkSetSize(static_cast<int>(pcs.size()))) return QString();
        return QString::fromStdString(context.getUserForteNuberInput());
    case PdfTool::IcVector: {
        QStringList parts;
        for(int value : context.getIcVector()) parts << QString::number(value);
        return QStringLiteral("<%1>").arg(parts.join(QStringLiteral(", ")));
    }
    default:
        return QString();
    }
}
}

DocumentWorkspace::DocumentWorkspace(QWidget *parent)
    : QWidget(parent), ui(new Ui_DocumentWorkspace)
{
    ui->setupUi(this);
    qApp->installEventFilter(this);

    m_leftBlock = new MainLeftBlock(ui->leftPanel);
    ui->leftLayout->addWidget(m_leftBlock);
    connectPdfPanel();
    connectMidiPanel();
    connectAnalysisPanel();

    m_calcWidget = new PCCalcWidget(&m_context, ui->rightPanel);
    ui->rightLayout->addWidget(m_calcWidget, 1);

    createResultsPanel();
    ui->rightLayout->addWidget(m_resultsPanel, 0);

    m_descriptionEditor = new ResultDescriptionEditor(this);

    m_calcWidget->setExecutor([this](std::unique_ptr<PCAction> action){
        perform(std::move(action));
    });
    connect(m_descriptionEditor, &ResultDescriptionEditor::saved, this,
            [this](int index, const PCString &description){
        perform(std::make_unique<EditDescriptionAction>(index, description));
    });
    applySettings();
}

void DocumentWorkspace::applySettings(){
    m_history.setLimit(static_cast<std::size_t>(AppSettings::historyLimit()));
}

bool DocumentWorkspace::eventFilter(QObject *watched, QEvent *event){
    if(event->type() == QEvent::KeyPress){
        const auto *key = static_cast<QKeyEvent *>(event);
        const auto *widget = qobject_cast<QWidget *>(watched);
        if(key->key() == Qt::Key_Space && key->modifiers() == Qt::NoModifier && widget && m_leftBlock
           && ui->leftPanel->isAncestorOf(widget) && m_leftBlock->isMidiPageShown()
           && !qobject_cast<const QLineEdit *>(widget)){
            if(!key->isAutoRepeat()) m_leftBlock->midiPanel()->togglePlayback();
            return true;
        }
    }
    if(event->type() == QEvent::MouseButtonPress || event->type() == QEvent::MouseButtonDblClick){
        for(auto *widget = qobject_cast<QWidget *>(watched); widget; widget = widget->parentWidget()){
            if(widget != ui->leftPanel && widget != ui->rightPanel) continue;
            if(isAncestorOf(widget)) setFocusedPanel(static_cast<QFrame *>(widget));
            break;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void DocumentWorkspace::setFocusedPanel(QFrame *panel){
    if(panel == m_focusedPanel) return;

    QWidget *focused = window()->focusWidget();
    if(focused && m_focusedPanel && m_focusedPanel->isAncestorOf(focused)) focused->clearFocus();

    QFrame *previous = m_focusedPanel;
    m_focusedPanel = panel;
    m_leftBlock->pdfPanel()->setShortcutsVisible(panel == ui->leftPanel);
    for(QFrame *frame : {previous, panel}){
        if(!frame) continue;
        frame->setProperty("panelFocus", frame == m_focusedPanel);
        frame->style()->unpolish(frame);
        frame->style()->polish(frame);
    }
}

void DocumentWorkspace::clearPanelFocus(){
    setFocusedPanel(nullptr);
}

bool DocumentWorkspace::handlePdfKey(int key){
    if(m_focusedPanel != ui->leftPanel || !m_leftBlock->isPdfPageShown()) return false;
    return m_leftBlock->pdfPanel()->handleKey(key);
}

bool DocumentWorkspace::handleMidiKey(int key){
    if(m_focusedPanel != ui->leftPanel || !m_leftBlock->isMidiPageShown() || key != Qt::Key_Space) return false;
    m_leftBlock->midiPanel()->togglePlayback();
    return true;
}

void DocumentWorkspace::connectPdfPanel(){
    PdfPanel *panel = m_leftBlock->pdfPanel();
    panel->setTextProvider([this](PdfTool tool){
        return annotationText(m_context, tool);
    });
    connect(panel, &PdfPanel::closeRequested, this, [this]{
        perform(std::make_unique<ReplacePdfAction>(PCString()));
    });
    connect(panel, &PdfPanel::annotationCreated, this, [this](const PdfAnnotation &annotation){
        perform(std::make_unique<AddPdfMarkAction>(annotation.toMark()));
    });
    connect(panel, &PdfPanel::styleRequested, this, [this](const PdfStyle &style){
        perform(std::make_unique<SetPdfStyleAction>(style));
    });
    connect(panel, &PdfPanel::fileDropped, this, [this, panel](const QString &path){
        if(!importPdf(path)) panel->showOpenError(path);
    });
    syncPdf();
}

bool DocumentWorkspace::importPdf(const QString &path){
    const PCBytesPtr pdfFile = readFile(path, kMaxPdfSize);
    if(!pdfFile || !PdfPageView::canOpen(*pdfFile)) return false;
    perform(std::make_unique<ReplacePdfAction>(path.toStdString(), pdfFile));
    m_leftBlock->showPdfPage();
    return true;
}

void DocumentWorkspace::syncPdf(){
    m_leftBlock->pdfPanel()->setState(m_context.getPdf(), m_context.getPdfStyle());
}

void DocumentWorkspace::connectMidiPanel(){
    MidiPanel *panel = m_leftBlock->midiPanel();
    connect(panel, &MidiPanel::closeRequested, this, [this]{
        perform(std::make_unique<ReplaceMidiAction>(PCString()));
    });
    connect(panel, &MidiPanel::fileDropped, this, [this, panel](const QString &path){
        if(!importMidi(path)) panel->showOpenError(path);
    });
    connect(panel, &MidiPanel::stateInitialized, this, [this](const MidiState &state){
        m_context.setMidi(state);
    });
    connect(panel, &MidiPanel::selectionChanged, this, [this](const MidiState &state){
        perform(std::make_unique<SetMidiSelectionAction>(state));
    });
    connect(panel, &MidiPanel::fillRequested, this, [this](const PCVector &pcs){
        perform(std::make_unique<ApplyCheckBoxesAction>(pcs));
        m_calcWidget->refresh();
    });
    syncMidi();
}

bool DocumentWorkspace::importMidi(const QString &path){
    const PCBytesPtr midiFile = readFile(path, kMaxMidiSize);
    if(!midiFile || !MidiPanel::canOpen(*midiFile)) return false;
    perform(std::make_unique<ReplaceMidiAction>(path.toStdString(), midiFile));
    m_leftBlock->showMidiPage();
    return true;
}

void DocumentWorkspace::syncMidi(){
    m_leftBlock->midiPanel()->setState(m_context.getMidi());
}

void DocumentWorkspace::connectAnalysisPanel(){
    AnalysisPanel *panel = m_leftBlock->analysisPanel();
    connect(panel, &AnalysisPanel::addTextRequested, this, [this]{
        perform(std::make_unique<AddTextBlockAction>());
    });
    connect(panel, &AnalysisPanel::addTextOnCanvasRequested, this, [this](int index){
        perform(std::make_unique<AddTextToCanvasAction>(PCString(), index));
    });
    connect(panel, &AnalysisPanel::addMatrixRequested, this, [this, panel](int index){
        if(m_context.getMatrixType() == PCCalc::PCMUndefined){
            panel->showMessage(tr("Сначала выберите тип матрицы в калькуляторе"));
            return;
        }
        if(!AddMatrixToCanvasAction::canCreate(m_context)){
            panel->showMessage(tr("Сначала задайте ряд из 3–9 звуков в калькуляторе"));
            return;
        }
        perform(std::make_unique<AddMatrixToCanvasAction>(index));
    });
    connect(panel, &AnalysisPanel::deleteTextRequested, this, [this](int id){
        perform(std::make_unique<DeleteTextBlockAction>(id));
    });
    connect(panel, &AnalysisPanel::editTextRequested, this, [this](int id, const PCString &text){
        perform(std::make_unique<EditTextBlockAction>(id, text));
    });
    connect(panel, &AnalysisPanel::placeRequested, this, [this](const AnalysisItem &item, int index){
        perform(std::make_unique<PlaceAnalysisItemAction>(item, index));
    });
    connect(panel, &AnalysisPanel::removeItemRequested, this, [this](int index){
        perform(std::make_unique<RemoveAnalysisItemAction>(index));
    });
    connect(panel, &AnalysisPanel::moveItemRequested, this, [this](int from, int to){
        perform(std::make_unique<MoveAnalysisItemAction>(from, to));
    });
    syncAnalysis();
}

void DocumentWorkspace::syncAnalysis(){
    m_leftBlock->analysisPanel()->setData(m_context.getAnalysis(), m_context.getResults());
}

void DocumentWorkspace::createResultsPanel(){
    m_resultsPanel = new ResultsPanel(ui->rightPanel);
    for(const PCResult &result : m_context.getResults())
        m_resultsPanel->addResult(result);

    connect(m_resultsPanel, &ResultsPanel::deleteRequested, this, [this](int index){
        perform(std::make_unique<DeleteResultAction>(index));
    });
    connect(m_resultsPanel, &ResultsPanel::moveRequested, this, [this](int from, int to){
        perform(std::make_unique<MoveResultAction>(from, to));
    });
    connect(m_resultsPanel, &ResultsPanel::editRequested, this, [this](int index){
        const auto &results = m_context.getResults();
        if(index < 0 || index >= static_cast<int>(results.size())) return;
        m_descriptionEditor->open(index, results[static_cast<size_t>(index)].getDesription());
    });
}

void DocumentWorkspace::perform(std::unique_ptr<PCAction> action){
    const size_t count = m_context.getResults().size();
    if(m_history.execute(std::move(action)) && m_context.getResults().size() > count)
        m_resultsPanel->addResult(m_context.getResults().back());
    syncPdf();
    syncMidi();
    syncAnalysis();
    updateModified();
}

void DocumentWorkspace::undo(){
    m_descriptionEditor->hide();
    if(m_history.undo()){
        rebuildViews();
        updateModified();
    }
}

void DocumentWorkspace::redo(){
    m_descriptionEditor->hide();
    if(m_history.redo()){
        rebuildViews();
        updateModified();
    }
}

PCSnapshot DocumentWorkspace::snapshot() const{
    return m_context.snapshot();
}

void DocumentWorkspace::restore(const PCSnapshot &snapshot){
    m_descriptionEditor->hide();
    m_context.restore(snapshot);
    m_history.clear();
    rebuildViews();
    updateModified();
}

void DocumentWorkspace::markSaved(){
    m_history.markClean();
    updateModified();
}

void DocumentWorkspace::updateModified(){
    const bool modified = !m_history.isClean();
    if(modified == m_context.isModified()) return;
    m_context.setModified(modified);
    emit modifiedChanged(modified);
}

void DocumentWorkspace::rebuildViews(){
    ResultsPanel *old = m_resultsPanel;
    createResultsPanel();
    m_resultsPanel->setVisible(!old->isHidden());
    delete ui->rightLayout->replaceWidget(old, m_resultsPanel);
    old->hide();
    old->deleteLater();
    m_calcWidget->refresh();
    syncPdf();
    syncMidi();
    syncAnalysis();
}

DocumentWorkspace::~DocumentWorkspace(){
    delete ui;
}

MainLeftBlock *DocumentWorkspace::leftBlock() const{
    return m_leftBlock;
}

PCCalcWidget *DocumentWorkspace::calcWidget() const{
    return m_calcWidget;
}

PCContext *DocumentWorkspace::context(){
    return &m_context;
}

void DocumentWorkspace::setLeftPanelVisible(bool visible){
    ui->leftPanel->setVisible(visible);
    if(!visible && m_focusedPanel == ui->leftPanel) clearPanelFocus();
    updatePanelProportions();
}

void DocumentWorkspace::setRightPanelVisible(bool visible){
    ui->rightPanel->setVisible(visible);
    if(!visible && m_focusedPanel == ui->rightPanel) clearPanelFocus();
    updatePanelProportions();
}

void DocumentWorkspace::setResultsPanelVisible(bool visible){
    m_resultsPanel->setVisible(visible);
    updatePanelProportions();
}

void DocumentWorkspace::resizeEvent(QResizeEvent *event){
    QWidget::resizeEvent(event);
    if(m_descriptionEditor) m_descriptionEditor->setGeometry(rect());
    updatePanelProportions();
}

void DocumentWorkspace::updatePanelProportions(){
    const int extra = m_resultsPanel->isHidden()
        ? 0
        : m_resultsPanel->minimumWidth() + ui->rightLayout->spacing();
    const int available = width() - ui->contentLayout->spacing();
    const int left = std::max(1, (available - extra) / 2);
    const int right = std::max(1, available - left);
    ui->contentLayout->setStretch(0, left);
    ui->contentLayout->setStretch(1, right);
}
