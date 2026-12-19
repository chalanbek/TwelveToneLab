#pragma once
#include <QWidget>
#include <array>
#include <functional>
#include <memory>
#include <vector>
#include "../PCDefines.h"
#include "../PCContext.h"
#include "../PCAction.h"

class Ui_PCCalcWidget;
class QCheckBox;
class QLabel;
class QPushButton;
class PCClockWidget;

class PCCalcWidget : public QWidget {
    Q_OBJECT
public:
    using Executor = std::function<void(std::unique_ptr<PCAction>)>;
    enum class CopyField { NormalForm, PrimeForm, ForteNumber, IcVector };

    explicit PCCalcWidget(PCContext *context, QWidget *parent = nullptr);
    ~PCCalcWidget() override;

    void applyForteNumber(const QString &number);
    void rotateSet(int semitones);
    void invertSet();
    void selectSubsetSize(int size);
    void selectSupsetSize(int size);
    void selectMatrixType(PCCalc::MatrixType type);
    PCCalc::MatrixType matrixType() const;
    void recordResult();
    void setExecutor(Executor executor);
    void copyToClipboard(CopyField field) const;
    void pasteSet();
    void clearSet();
    void refresh();

public slots:
    void userSetInputApply();

private slots:
    void userForteNumberInputApply();
    void userPcsCheckboxApply();
    void userPcsCheckboxClear();
    void onSubsetTypeChanged(int index);
    void onSupsetTypeChanged(int index);
    void onMatrixTypeChanged(int index);
    void onClockPcClicked(int pc);

private:
    void connectSignals();
    void perform(std::unique_ptr<PCAction> action);
    std::vector<int> checkedPcs() const;
    void syncCheckBoxes();
    void syncControls();
    void updateTextFields();
    void updateRecordButton();
    void updateZMateButton();
    void updateRelatedSets();
    void populateMatrixTypes();
    void placeMatrix(const PCMatrix &matrix);

    Ui_PCCalcWidget *ui;
    std::array<QCheckBox*, 12> m_pcsCheckBoxes{};
    PCContext *m_context {nullptr};
    Executor m_executor;
    PCClockWidget *m_clockWidget {nullptr};
    QLabel *m_primeFormLabel {nullptr};
    QLabel *m_icVectorLabel {nullptr};
    QPushButton *m_zMateButton {nullptr};
};
