// calculator.cpp

#include "calculator.h"
#include <QGridLayout>
#include <QPushButton>
#include <QDebug>
#include <QMessageBox>

// ====================================================================
// Calculator::Calculator 생성자 (UI 구성)
// ====================================================================

Calculator::Calculator(QWidget *parent) : QWidget(parent)
{
    // 1. 디스플레이 (QLineEdit) 설정
    display = new QLineEdit("0");
    display->setReadOnly(true); // 읽기 전용
    display->setAlignment(Qt::AlignRight);
    display->setMinimumHeight(50);
    display->setStyleSheet("font-size: 20px; padding: 5px; border: 1px solid gray; background-color: #EFEFEF;");

    QGridLayout *layout = new QGridLayout(this);
    layout->addWidget(display, 0, 0, 1, 4);

    createButtons(); // 버튼 생성 및 레이아웃에 추가

    setLayout(layout);
    setWindowTitle("Qt Calculator");
    resize(300, 300);
}

// ====================================================================
// 보조 함수: 버튼 생성 및 배치
// ====================================================================

void Calculator::createButtons() {
    // 라벨, 행, 열 정의
    QList<QPair<QString, QPoint>> buttons = {
        {"C", {1, 0}}, {"/", {1, 3}},
        {"7", {2, 0}}, {"8", {2, 1}}, {"9", {2, 2}}, {"*", {2, 3}},
        {"4", {3, 0}}, {"5", {3, 1}}, {"6", {3, 2}}, {"-", {3, 3}},
        {"1", {4, 0}}, {"2", {4, 1}}, {"3", {4, 2}}, {"+", {4, 3}},
        {"0", {5, 0}}, {".", {5, 1}}, {"=", {5, 2}}
    };

    QGridLayout *layout = qobject_cast<QGridLayout*>(this->layout());
    if (!layout) return;

    foreach (const auto &item, buttons) {
        QPushButton *btn = new QPushButton(item.first);
        btn->setMinimumHeight(50);

        // 시그널/슬롯 연결
        if (item.first.at(0).isDigit() || item.first == ".") {
            connect(btn, &QPushButton::clicked, this, &Calculator::numberClicked);
        } else if (item.first == "C") {
            connect(btn, &QPushButton::clicked, this, &Calculator::clearClicked);
        } else if (item.first == "=") {
            connect(btn, &QPushButton::clicked, this, &Calculator::equalClicked);
        } else { // 연산자
            connect(btn, &QPushButton::clicked, this, &Calculator::operatorClicked);
        }

        layout->addWidget(btn, item.second.x(), item.second.y());
    }
}

// ====================================================================
// 슬롯 함수
// ====================================================================

// numberClicked와 appendNumber 통합
void Calculator::numberClicked()
{
    QPushButton *btn = qobject_cast<QPushButton*>(sender());
    QString num = btn->text();
    QString currentText = display->text();

    if (waitingForOperand) {
        if (num == "." && !currentText.contains('.')) {
            // 소수점으로 시작 시 "0."으로 시작
            updateDisplay("0.");
        } else {
            updateDisplay(num);
        }
        waitingForOperand = false;
        
    } else {
        // 소수점 중복 방지
        if (num == "." && currentText.contains('.')) {
            return;
        }
        // 디스플레이가 "0"이면 숫자 대체, 아니면 추가
        if (currentText == "0" && num != ".") {
            updateDisplay(num);
        } else {
            updateDisplay(currentText + num);
        }
    }
}

void Calculator::operatorClicked()
{
    QPushButton *btn = qobject_cast<QPushButton*>(sender());
    qreal value = display->text().toDouble();

    if (pendingOperator != None && !waitingForOperand)
        performCalculation(value); // 이전 연산자가 대기 중이면 바로 계산

    storedValue = value;
    waitingForOperand = true;

    // 문자열 연산자를 enum으로 변환하여 저장
    QString opText = btn->text();
    if (opText == "+") pendingOperator = Addition;
    else if (opText == "-") pendingOperator = Subtraction;
    else if (opText == "*") pendingOperator = Multiplication;
    else if (opText == "/") pendingOperator = Division;
}

void Calculator::equalClicked()
{
    qreal operand = display->text().toDouble();
    performCalculation(operand);
    
    pendingOperator = None;
    storedValue = display->text().toDouble(); // 결과를 새로운 저장 값으로 설정
    waitingForOperand = true;
}

void Calculator::clearClicked()
{
    // 'C' 클릭 시 전체 상태 초기화
    updateDisplay("0");
    storedValue = 0.0;
    pendingOperator = None;
    waitingForOperand = true;
}

// ====================================================================
// 계산 로직
// ====================================================================

void Calculator::performCalculation(qreal operand)
{
    qreal result = storedValue;

    if (pendingOperator == Addition) result += operand;
    else if (pendingOperator == Subtraction) result -= operand;
    else if (pendingOperator == Multiplication) result *= operand;
    else if (pendingOperator == Division) {
        if (operand == 0.0) {
            updateDisplay("Error");
            pendingOperator = None;
            storedValue = 0.0;
            waitingForOperand = true;
            return;
        }
        result /= operand;
    }

    updateDisplay(QString::number(result, 'g', 15));
    storedValue = result;
}

void Calculator::updateDisplay(const QString &text) {
    display->setText(text);
    // [UX 개선] QLineEdit는 QLabel보다 갱신이 빠르나, 안전을 위해 repaint 호출
    display->repaint(); 
}
