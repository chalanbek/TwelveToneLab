#pragma once
#include <QWidget>
#include "../../PcCalculator/PCContext.h"

class Ui_DocumentWorkspace;
class MainLeftBlock;
class PCCalcWidget;

// Рабочая область одного открытого файла.
// Содержит левую панель (MainLeftBlock) и правую панель (PCCalcWidget)
// и владеет контекстом данных этого файла.
// MainWindow хранит по одному DocumentWorkspace на каждую вкладку файла
// в QStackedWidget (workspaceStack).
class DocumentWorkspace : public QWidget {
    Q_OBJECT
public:
    explicit DocumentWorkspace(QWidget *parent = nullptr);
    ~DocumentWorkspace() override;

    MainLeftBlock *leftBlock() const;
    PCCalcWidget  *calcWidget() const;
    PCContext     *context();

private:
    Ui_DocumentWorkspace *ui;

    // Контекст объявлен до дочерних виджетов, чтобы существовать к моменту их создания.
    // Дочерние виджеты не обращаются к нему в деструкторах, поэтому порядок удаления безопасен.
    PCContext      m_context;
    MainLeftBlock *m_leftBlock  = nullptr;
    PCCalcWidget  *m_calcWidget = nullptr;
};
