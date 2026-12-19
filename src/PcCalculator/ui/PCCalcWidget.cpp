#include "PCCalcWidget.h"
#include "ui_PCCalcWidget.h"
#include "PCClockWidget.h"

#include <QCheckBox>
#include <QComboBox>
#include <QClipboard>
#include <QFrame>
#include <QGuiApplication>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStringList>
#include <QStyle>
#include <QVBoxLayout>
#include <algorithm>

namespace {
constexpr int kTransposeButtonSize = 28;
constexpr int kTransposeSpacing    = 4;
constexpr int kInfoCardHInset      = 12;
constexpr int kInfoCardVInset      = 8;
constexpr int kInfoCardSpacing     = 2;
constexpr int kInfoRowSpacing      = 8;
constexpr int kInfoRowPosition     = 2;
constexpr int kButtonsSpacing      = 6;

QString icVectorText(const ICVector &icv){
    QStringList parts;
    for(int value : icv) parts << QString::number(value);
    return QStringLiteral("<%1>").arg(parts.join(QStringLiteral(", ")));
}

QString primeFormText(PCPitches pcs){
    pcs.primalise();
    return QStringLiteral("(%1)").arg(QString::fromStdString(pcs.toString()));
}

QLabel *addInfoCard(QHBoxLayout *row, QWidget *parent, const QString &caption){
    auto *card = new QFrame(parent);
    card->setObjectName(QStringLiteral("infoCard"));
    card->setStyleSheet(QStringLiteral(
        "QFrame#infoCard{"
        "background-color:#14161b;"
        "border:1px solid #2a2e38;"
        "border-radius:8px;}"
        "QLabel#infoValue{font-size:11pt;}"));

    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(kInfoCardHInset, kInfoCardVInset, kInfoCardHInset, kInfoCardVInset);
    layout->setSpacing(kInfoCardSpacing);

    auto *captionLabel = new QLabel(caption, card);
    captionLabel->setProperty("sectionTitle", true);

    auto *valueLabel = new QLabel(card);
    valueLabel->setObjectName(QStringLiteral("infoValue"));
    valueLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

    layout->addWidget(captionLabel);
    layout->addWidget(valueLabel);
    row->addWidget(card, 1);
    return valueLabel;
}
}

PCCalcWidget::PCCalcWidget(PCContext *context, QWidget *parent)
    : QWidget(parent), ui(new Ui_PCCalcWidget), m_context(context)
{
    ui->setupUi(this);

    for (int i = 0; i < 12; ++i)
        m_pcsCheckBoxes[i] = findChild<QCheckBox*>(QStringLiteral("pcCheck%1").arg(i));

    auto *infoRow = new QHBoxLayout;
    infoRow->setSpacing(kInfoRowSpacing);
    m_primeFormLabel = addInfoCard(infoRow, this, tr("Простая форма"));
    m_icVectorLabel = addInfoCard(infoRow, this, tr("Вектор интервалов"));
    ui->rootLayout->insertLayout(kInfoRowPosition, infoRow);

    m_zMateButton = new QPushButton(tr("z-mate"), this);
    m_zMateButton->setProperty("secondary", true);
    m_zMateButton->setCursor(Qt::PointingHandCursor);
    m_zMateButton->setEnabled(false);

    auto *invertButton = new QPushButton(tr("инвертировать"), this);
    invertButton->setProperty("secondary", true);
    invertButton->setCursor(Qt::PointingHandCursor);

    QPushButton *applyButton = ui->pcsCheckboxApplyButton;
    QPushButton *recordButton = ui->pcsCheckboxRecordButton;
    QPushButton *clearButton = ui->pcsCheckboxClearButton;
    ui->checksButtons->removeWidget(applyButton);
    ui->checksButtons->removeWidget(clearButton);
    ui->checksRow->removeWidget(recordButton);

    auto *buttonsGrid = new QGridLayout;
    buttonsGrid->setHorizontalSpacing(kButtonsSpacing);
    buttonsGrid->setVerticalSpacing(kButtonsSpacing);
    buttonsGrid->addWidget(applyButton, 0, 0, 1, 2);
    buttonsGrid->addWidget(recordButton, 0, 2);
    buttonsGrid->addWidget(clearButton, 1, 0);
    buttonsGrid->addWidget(invertButton, 1, 1);
    buttonsGrid->addWidget(m_zMateButton, 1, 2);
    ui->checksButtons->addLayout(buttonsGrid);
    ui->checksButtons->addStretch(1);

    auto *transposeColumn = new QVBoxLayout;
    transposeColumn->setContentsMargins(0, 0, 0, 0);
    transposeColumn->setSpacing(kTransposeSpacing);

    auto *transposeUpButton   = new QPushButton(QString::fromUtf8("▲"), this);
    auto *transposeDownButton = new QPushButton(QString::fromUtf8("▼"), this);
    for(QPushButton *button : {transposeUpButton, transposeDownButton}){
        button->setProperty("secondary", true);
        button->setCursor(Qt::PointingHandCursor);
        button->setFixedSize(kTransposeButtonSize, kTransposeButtonSize);
        button->setStyleSheet(QStringLiteral("padding: 0px; font-size: 8pt;"));
        transposeColumn->addWidget(button);
    }
    ui->inputGrid->addLayout(transposeColumn, 0, 3, 2, 1);

    m_clockWidget = new PCClockWidget(this);
    ui->setsGrid->addWidget(m_clockWidget, 3, 1, 2, 1);

    populateMatrixTypes();

    connectSignals();

    connect(invertButton, &QPushButton::clicked, this, &PCCalcWidget::invertSet);

    connect(transposeUpButton,   &QPushButton::clicked, this, [this]{ rotateSet(1); });
    connect(transposeDownButton, &QPushButton::clicked, this, [this]{ rotateSet(-1); });

    updateRecordButton();
    updateTextFields();
}

PCCalcWidget::~PCCalcWidget(){
    delete ui;
}

void PCCalcWidget::applyForteNumber(const QString &number){
    ui->forteNumberInputLineEdit->setText(number);
    userForteNumberInputApply();
}

void PCCalcWidget::invertSet(){
    perform(std::make_unique<InvertAction>());
}

void PCCalcWidget::selectSubsetSize(int size){
    ui->subsetTypeComboBox->setCurrentIndex(size < 0 ? 0 : size - 2);
}

void PCCalcWidget::selectSupsetSize(int size){
    ui->supsetTypeComboBox->setCurrentIndex(size < 0 ? 0 : size - 2);
}

void PCCalcWidget::selectMatrixType(PCCalc::MatrixType type){
    ui->matrixTypeComboBox->setCurrentIndex(static_cast<int>(type) + 1);
}

PCCalc::MatrixType PCCalcWidget::matrixType() const{
    const int index = ui->matrixTypeComboBox->currentIndex();
    return static_cast<PCCalc::MatrixType>(index <= 0 ? -1 : index - 1);
}

void PCCalcWidget::recordResult(){
    ui->pcsCheckboxRecordButton->click();
}

void PCCalcWidget::setExecutor(Executor executor){
    m_executor = std::move(executor);
}

void PCCalcWidget::perform(std::unique_ptr<PCAction> action){
    if(!m_executor) return;
    m_executor(std::move(action));
    if(auto *edit = qobject_cast<QLineEdit *>(focusWidget())) edit->clearFocus();
    refresh();
}

void PCCalcWidget::refresh(){
    syncCheckBoxes();
    syncControls();
    updateTextFields();
}

void PCCalcWidget::pasteSet(){
    const QString text = QGuiApplication::clipboard()->text().simplified();
    if(!text.isEmpty()) perform(std::make_unique<ApplySetInputAction>(text.toStdString()));
}

void PCCalcWidget::clearSet(){
    perform(std::make_unique<ClearSetAction>());
}

void PCCalcWidget::copyToClipboard(CopyField field) const{
    PCPitches pcs = m_context->getNormalForm();
    if(pcs.size() == 0) return;

    QString text;
    switch(field){
    case CopyField::NormalForm:
        text = QString::fromStdString(pcs.toString());
        break;
    case CopyField::PrimeForm:
        pcs.primalise();
        text = QString::fromStdString(pcs.toString());
        break;
    case CopyField::ForteNumber:
        if(!PCCalc::checkSetSize(static_cast<int>(pcs.size()))) return;
        text = QString::fromStdString(m_context->getUserForteNuberInput());
        break;
    case CopyField::IcVector:
        text = icVectorText(m_context->getIcVector());
        break;
    }
    QGuiApplication::clipboard()->setText(text);
}

void PCCalcWidget::connectSignals(){
    connect(ui->userSetInputButton,         &QPushButton::clicked, this, &PCCalcWidget::userSetInputApply);
    connect(ui->userForteNumberInputButton, &QPushButton::clicked, this, &PCCalcWidget::userForteNumberInputApply);
    connect(ui->pcsCheckboxApplyButton,     &QPushButton::clicked, this, &PCCalcWidget::userPcsCheckboxApply);
    connect(ui->pcsCheckboxRecordButton,    &QPushButton::clicked, this, [this]{
        if(m_executor) m_executor(std::make_unique<RecordResultAction>());
    });
    connect(ui->pcsCheckboxClearButton,     &QPushButton::clicked, this, &PCCalcWidget::userPcsCheckboxClear);
    connect(m_zMateButton,                  &QPushButton::clicked, this, [this]{
        perform(std::make_unique<ZMateAction>());
    });

    connect(ui->setInputLineEdit,         &QLineEdit::returnPressed, this, &PCCalcWidget::userSetInputApply);
    connect(ui->forteNumberInputLineEdit, &QLineEdit::returnPressed, this, &PCCalcWidget::userForteNumberInputApply);

    connect(ui->subsetTypeComboBox, &QComboBox::currentIndexChanged, this, &PCCalcWidget::onSubsetTypeChanged);
    connect(ui->supsetTypeComboBox, &QComboBox::currentIndexChanged, this, &PCCalcWidget::onSupsetTypeChanged);

    connect(ui->matrixTypeComboBox, &QComboBox::currentIndexChanged, this, &PCCalcWidget::onMatrixTypeChanged);

    connect(m_clockWidget, &PCClockWidget::pcClicked,       this, &PCCalcWidget::onClockPcClicked);
    connect(m_clockWidget, &PCClockWidget::rotateRequested, this, &PCCalcWidget::rotateSet);
}

std::vector<int> PCCalcWidget::checkedPcs() const{
    std::vector<int> result;
    for (int i = 0; i < 12; ++i)
        if (m_pcsCheckBoxes[i]->isChecked()) result.push_back(i);
    return result;
}

void PCCalcWidget::syncCheckBoxes(){
    for(int k = 0; k < 12; ++k)
        m_pcsCheckBoxes[k]->setChecked(m_context->contains(k));
}

void PCCalcWidget::syncControls(){
    auto select = [](QComboBox *box, int index){
        const QSignalBlocker blocker(box);
        box->setCurrentIndex(index);
    };
    const int subsets = static_cast<int>(m_context->getSubSetsType());
    const int supsets = static_cast<int>(m_context->getSupSetsType());
    select(ui->subsetTypeComboBox, subsets < 0 ? 0 : subsets - 2);
    select(ui->supsetTypeComboBox, supsets < 0 ? 0 : supsets - 2);
    select(ui->matrixTypeComboBox, static_cast<int>(m_context->getMatrixType()) + 1);
}

void PCCalcWidget::rotateSet(int semitones){
    perform(std::make_unique<TransposeAction>(semitones));
}

void PCCalcWidget::updateTextFields(){
    PCString userSetInput         = m_context->getUserSetInput();
    PCString userForteNumberInput = m_context->getUserForteNuberInput();

    ui->setInputLineEdit->setText(QString::fromStdString(userSetInput));
    ui->forteNumberInputLineEdit->setText(QString::fromStdString(userForteNumberInput));
    placeMatrix(m_context->getMatrix());
    updateRelatedSets();
    updateRecordButton();
    updateZMateButton();

    const PCPitches normalForm = m_context->getNormalForm();
    m_clockWidget->setPcs(normalForm);
    if(normalForm.size() == 0){
        const QString placeholder = QString::fromUtf8("—");
        m_primeFormLabel->setText(placeholder);
        m_icVectorLabel->setText(placeholder);
    }
    else{
        m_primeFormLabel->setText(primeFormText(normalForm));
        m_icVectorLabel->setText(icVectorText(m_context->getIcVector()));
    }
}

void PCCalcWidget::updateRecordButton(){
    QPushButton *button = ui->pcsCheckboxRecordButton;
    const bool valid = PCCalc::checkSetSize(static_cast<int>(m_context->getNormalForm().size()));
    button->setProperty("primary", valid);
    button->setProperty("secondary", !valid);
    button->style()->unpolish(button);
    button->style()->polish(button);
    button->setEnabled(valid);
}

void PCCalcWidget::updateZMateButton(){
    const bool hasMate = !m_context->getZMateNumber().empty();
    m_zMateButton->setProperty("primary", hasMate);
    m_zMateButton->setProperty("secondary", !hasMate);
    m_zMateButton->style()->unpolish(m_zMateButton);
    m_zMateButton->style()->polish(m_zMateButton);
    m_zMateButton->setEnabled(hasMate);
}

void PCCalcWidget::updateRelatedSets(){
    ui->subsetView->setPlainText(QString::fromStdString(m_context->getSubSetsText()));
    ui->supsetView->setPlainText(QString::fromStdString(m_context->getSupSetsText()));
}

void PCCalcWidget::userSetInputApply(){
    const QString text = ui->setInputLineEdit->text();
    perform(std::make_unique<ApplySetInputAction>(text.toStdString()));
}

void PCCalcWidget::userForteNumberInputApply(){
    const QString text = ui->forteNumberInputLineEdit->text();
    perform(std::make_unique<ApplyForteNumberAction>(text.toStdString()));
}

void PCCalcWidget::userPcsCheckboxApply(){
    perform(std::make_unique<ApplyCheckBoxesAction>(checkedPcs()));
}

void PCCalcWidget::userPcsCheckboxClear(){
    for (auto *it : m_pcsCheckBoxes) it->setChecked(false);
}

void PCCalcWidget::onSubsetTypeChanged(int index){
    const int size = index == 0 ? -1 : index + 2;
    PCCalc::SetType type = static_cast<PCCalc::SetType>(size);
    m_context->setSubSetsType(type);
    updateRelatedSets();
}

void PCCalcWidget::onSupsetTypeChanged(int index){
    const int size = index == 0 ? -1 : index + 2;
    PCCalc::SetType type = static_cast<PCCalc::SetType>(size);
    m_context->setSupSetsType(type);
    updateRelatedSets();
}

void PCCalcWidget::onMatrixTypeChanged(int index){
    const int value = index == 0 ? -1 : index - 1;
    PCCalc::MatrixType type = static_cast<PCCalc::MatrixType>(value);
    m_context->setMatrixType(type);
    placeMatrix(m_context->getMatrix());
}

void PCCalcWidget::onClockPcClicked(int pc){
    if(m_context->contains(pc)) perform(std::make_unique<RemovePcAction>(pc));
    else perform(std::make_unique<AddPcAction>(pc));
}

void PCCalcWidget::populateMatrixTypes(){
    for(const char *name : PCCalc::mTypesNames)
        ui->matrixTypeComboBox->addItem(QString::fromUtf8(name));
}

void PCCalcWidget::placeMatrix(const PCMatrix &matrix){
    QGridLayout *grid = ui->matrixLayout;

    while(QLayoutItem *item = grid->takeAt(0)){
        delete item->widget();
        delete item;
    }
    for(int i = 0; i < grid->rowCount(); ++i) grid->setRowStretch(i, 0);
    for(int i = 0; i < grid->columnCount(); ++i) grid->setColumnStretch(i, 0);

    const int n = static_cast<int>(matrix.size());
    if(n == 0) return;

    for(int i = 0; i <= n; ++i){
        grid->setRowStretch(i, 1);
        grid->setColumnStretch(i, 1);
    }

    const PCPitches &x = matrix.getX();
    const PCPitches &y = matrix.getY();
    for(int i = 1; i <= n; ++i){
        const size_t k = static_cast<size_t>(i - 1);
        auto *colCaption = new QLabel(k < x.size() ? QString::number(x[i - 1]) : QString(), ui->matrixFrame);
        auto *rowCaption = new QLabel(k < y.size() ? QString::number(y[i - 1]) : QString(), ui->matrixFrame);
        colCaption->setAlignment(Qt::AlignCenter);
        rowCaption->setAlignment(Qt::AlignCenter);
        colCaption->setProperty("matrixCaption", true);
        rowCaption->setProperty("matrixCaption", true);
        grid->addWidget(colCaption, 0, i);
        grid->addWidget(rowCaption, i, 0);
    }

    const PCMatrixData &matrixData = matrix.getMatrixData();
    for(int i = 0; i < n; ++i){
        const std::vector<int> &row = matrixData[static_cast<size_t>(i)];
        const int cols = std::min(n, static_cast<int>(row.size()));
        for(int j = 0; j < cols; ++j){
            auto *cell = new QLabel(QString::number(row[static_cast<size_t>(j)]), ui->matrixFrame);
            cell->setAlignment(Qt::AlignCenter);
            cell->setProperty("matrixCell", true);
            cell->setProperty("matrixTop", i == 0);
            cell->setProperty("matrixLeft", j == 0);
            grid->addWidget(cell, i + 1, j + 1);
        }
    }
}
