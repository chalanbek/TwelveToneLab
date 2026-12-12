#pragma once
#include <QWidget>

class Ui_MainLeftBlock;

class MainLeftBlock : public QWidget {
    Q_OBJECT
public:
    explicit MainLeftBlock(QWidget *parent = nullptr);
    ~MainLeftBlock() override;

private:
    void connectSignals();

    Ui_MainLeftBlock *ui;
};
