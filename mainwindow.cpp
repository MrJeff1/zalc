#include "mainwindow.h"

#include <QPushButton>
#include <QLineEdit>
#include <QRegularExpression>
#include <QStack>
#include <QChar>
#include <cmath>
#include <cctype>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    ui.setupUi(this);

    // Connect digit and operator buttons generically
    const auto connectButtons = [&](const QString &filter)
    {
        auto buttons = this->findChildren<QPushButton *>();
        for (auto *b : buttons)
        {
            if (!b->text().isEmpty())
            {
                // Connect numeric and operator visible buttons except '='
                if (b->text() == "=")
                    continue;
                if (b->text() == "C" || b->text() == "<-")
                    continue;
                if (b->text() == "+/-")
                    continue;
                if (b->text() == "%")
                    continue;
                connect(b, &QPushButton::clicked, this, &MainWindow::appendText);
            }
        }
    };

    connectButtons("");

    // Dot
    connect(ui.pushButton_5, &QPushButton::clicked, this, &MainWindow::dotPressed);
    // Clear
    connect(ui.pushButton_15, &QPushButton::clicked, this, &MainWindow::clearPressed);
    // Backspace
    connect(ui.pushButton_16, &QPushButton::clicked, this, &MainWindow::backspacePressed);
    // Sign toggle
    connect(ui.pushButton_9, &QPushButton::clicked, this, &MainWindow::signTogglePressed);
    // Percent
    connect(ui.pushButton_13, &QPushButton::clicked, this, &MainWindow::percentPressed);
    // Evaluate
    connect(ui.pushButton_14, &QPushButton::clicked, this, &MainWindow::evaluatePressed);
    // Enter key in lineEdit also evaluates
    connect(ui.lineEdit, &QLineEdit::returnPressed, this, &MainWindow::evaluatePressed);
}

MainWindow::~MainWindow() {}

void MainWindow::appendText()
{
    auto *b = qobject_cast<QPushButton *>(sender());
    if (!b)
        return;
    const QString t = b->text();
    QString cur = ui.lineEdit->text();
    // Append text; if previous text was result and user starts entering digits, replace
    if (!cur.isEmpty() && cur == ui.lineEdit->placeholderText())
    {
        ui.lineEdit->clear();
    }
    ui.lineEdit->setText(cur + t);
}

void MainWindow::dotPressed()
{
    QString cur = ui.lineEdit->text();
    // Prevent multiple dots in last number
    int i = cur.length() - 1;
    while (i >= 0 && (cur[i].isDigit() || cur[i] == '.'))
        --i;
    QString last = cur.mid(i + 1);
    if (!last.contains('.'))
        ui.lineEdit->setText(cur + '.');
}

void MainWindow::clearPressed()
{
    ui.lineEdit->clear();
}

void MainWindow::backspacePressed()
{
    QString cur = ui.lineEdit->text();
    if (!cur.isEmpty())
        cur.chop(1);
    ui.lineEdit->setText(cur);
}

void MainWindow::signTogglePressed()
{
    QString cur = ui.lineEdit->text();
    // If it's a single number, toggle sign
    QRegularExpression re(R"(([-+]?[0-9]*\.?[0-9]+))");
    QRegularExpressionMatch match = re.match(cur);
    if (match.hasMatch() && match.capturedLength() == cur.length())
    {
        double v = cur.toDouble();
        v = -v;
        ui.lineEdit->setText(QString::number(v));
        return;
    }
    // Otherwise, try to change sign of last number in the expression
    int i = cur.length() - 1;
    while (i >= 0 && (cur[i].isDigit() || cur[i] == '.'))
        --i;
    int start = i + 1;
    QString last = cur.mid(start);
    if (!last.isEmpty())
    {
        double v = last.toDouble();
        QString before = cur.left(start);
        before += QString::number(-v);
        ui.lineEdit->setText(before);
    }
}

void MainWindow::percentPressed()
{
    QString cur = ui.lineEdit->text();
    // If whole text is a number, divide by 100
    bool ok;
    double v = cur.toDouble(&ok);
    if (ok)
    {
        ui.lineEdit->setText(QString::number(v / 100.0));
        return;
    }
    // Otherwise append '%' sign (we'll interpret it in evaluation as /100 for the number immediately before it)
    ui.lineEdit->setText(cur + "%");
}

// Simple shunting-yard implementation supporting + - * / and parentheses, and '%' as percent suffix

static int precedence(const QChar &op)
{
    if (op == '+' || op == '-')
        return 1;
    if (op == '*' || op == '/')
        return 2;
    return 0;
}

static bool isOp(const QChar &c)
{
    return c == '+' || c == '-' || c == '*' || c == '/';
}

// Replace occurrences like 50% with (50/100)
static QString preprocessPercent(const QString &s)
{
    QString out;
    int i = 0;
    while (i < s.length())
    {
        if (s[i].isDigit() || s[i] == '.')
        {
            int start = i;
            while (i < s.length() && (s[i].isDigit() || s[i] == '.'))
                ++i;
            if (i < s.length() && s[i] == '%')
            {
                QString num = s.mid(start, i - start);
                out += "(" + num + "/100)";
                ++i; // skip %
            }
            else
            {
                out += s.mid(start, i - start);
            }
        }
        else
        {
            out += s[i];
            ++i;
        }
    }
    return out;
}

double MainWindow::evaluateExpression(const QString &expr, bool &ok)
{
    ok = false;
    QString s = expr;
    s.remove(' ');
    s = preprocessPercent(s);
    // Tokenize
    QVector<QString> outputQueue;
    QStack<QChar> opStack;

    for (int i = 0; i < s.length();)
    {
        QChar c = s[i];
        if (c.isDigit() || c == '.')
        {
            int j = i;
            while (j < s.length() && (s[j].isDigit() || s[j] == '.'))
                ++j;
            outputQueue.append(s.mid(i, j - i));
            i = j;
        }
        else if (c == '(')
        {
            opStack.push(c);
            ++i;
        }
        else if (c == ')')
        {
            while (!opStack.isEmpty() && opStack.top() != '(')
            {
                outputQueue.append(QString(opStack.pop()));
            }
            if (opStack.isEmpty())
                return 0; // mismatched
            opStack.pop();
            ++i;
        }
        else if (isOp(c) || c == '+' || c == '-')
        {
            // handle unary minus
            if ((c == '+' || c == '-') && (i == 0 || s[i - 1] == '(' || isOp(s[i - 1])))
            {
                // unary => treat as 0 <op> number by appending 0 then operator
                outputQueue.append("0");
            }
            while (!opStack.isEmpty() && precedence(opStack.top()) >= precedence(c))
            {
                outputQueue.append(QString(opStack.pop()));
            }
            opStack.push(c);
            ++i;
        }
        else
        {
            // unknown char
            ++i;
        }
    }
    while (!opStack.isEmpty())
    {
        if (opStack.top() == '(' || opStack.top() == ')')
            return 0;
        outputQueue.append(QString(opStack.pop()));
    }

    // Evaluate RPN
    QStack<double> valStack;
    for (const QString &tok : outputQueue)
    {
        if (tok.isEmpty())
            continue;
        if (tok[0].isDigit() || (tok[0] == '.' && tok.size() > 1) || (tok.size() > 1 && (tok[0] == '-' || tok[0] == '+') && tok[1].isDigit()))
        {
            valStack.push(tok.toDouble());
        }
        else if (tok.size() == 1 && isOp(tok[0]))
        {
            if (valStack.size() < 2)
                return 0;
            double b = valStack.pop();
            double a = valStack.pop();
            double r = 0;
            switch (tok[0].toLatin1())
            {
            case '+':
                r = a + b;
                break;
            case '-':
                r = a - b;
                break;
            case '*':
                r = a * b;
                break;
            case '/':
                if (b == 0)
                    return 0;
                r = a / b;
                break;
            default:
                return 0;
            }
            valStack.push(r);
        }
        else
        {
            return 0;
        }
    }

    if (valStack.size() == 1)
    {
        ok = true;
        return valStack.top();
    }
    return 0;
}

void MainWindow::evaluatePressed()
{
    QString cur = ui.lineEdit->text();
    bool ok;
    double r = evaluateExpression(cur, ok);
    if (ok)
    {
        ui.lineEdit->setText(QString::number(r));
    }
    else
    {
        ui.lineEdit->setText("Error");
    }
}
