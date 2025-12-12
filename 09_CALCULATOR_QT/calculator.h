// calculator.h

#ifndef CALCULATOR_H
#define CALCULATOR_H

#include <QWidget>
#include <QPushButton>
#include <QLineEdit> // QLabel 대신 QLineEdit 사용 (UX 개선)
#include <QGridLayout>

class Calculator : public QWidget
{
    Q_OBJECT

    // 연산자를 enum으로 정의하여 문자열 비교 대신 정수 비교 사용 (안전성 및 명확성 향상)
    enum Operator {
        None,
        Addition,
        Subtraction,
        Multiplication,
        Division
    };

public:
    Calculator(QWidget *parent = nullptr);

private slots:
    void numberClicked();
    void operatorClicked();
    void equalClicked(); // '=' 버튼
    void clearClicked(); // 'C' 또는 'AC' 버튼

private:
    QLineEdit *display; // QLabel 대신 QLineEdit (읽기 전용) 사용

    Operator pendingOperator = None; // enum 사용
    qreal storedValue = 0.0;        // qreal 사용
    bool waitingForOperand = true;

    // 보조 함수
    void performCalculation(qreal operand);
    void createButtons();
    void updateDisplay(const QString &text); // 디스플레이 텍스트 업데이트 전용 함수
};

#endif // CALCULATOR_H
