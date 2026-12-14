#pragma once
#include <QWidget>
#include <array>
#include <vector>
#include "../PCDefines.h"
#include "../PCContext.h"

class Ui_PCCalcWidget;
class QCheckBox;
class QLabel;
class PCClockWidget;

class PCCalcWidget : public QWidget {
    Q_OBJECT
public:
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

public slots:
    void userSetInputApply();

signals:
    void recordRequested();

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
    std::vector<int> checkedPcs() const;
    void syncCheckBoxes();
    void updateTextFields();
    void updateRecordButton();
    void updateRelatedSets();
    void populateMatrixTypes();
    void placeMatrix(const PCMatrix &matrix);

    Ui_PCCalcWidget *ui;
    std::array<QCheckBox*, 12> m_pcsCheckBoxes{};
    PCContext *m_context {nullptr};
    PCClockWidget *m_clockWidget {nullptr};
    QLabel *m_icVectorLabel {nullptr};
};