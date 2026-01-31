#pragma once

#include <QMainWindow>
#include "ui_mainmenu.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void appendText();
    void dotPressed();
    void clearPressed();
    void backspacePressed();
    void signTogglePressed();
    void percentPressed();
    void evaluatePressed();

private:
    Ui::MainWindow ui;

    // Evaluation helpers
    double evaluateExpression(const QString &expr, bool &ok);
};
