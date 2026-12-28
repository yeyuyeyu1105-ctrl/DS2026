#include "../../mystl/stack.hpp"

#include <cctype>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

int getPrecedence(char op) {
    if (op == '+' || op == '-') {
        return 1;
    }
    if (op == '*' || op == '/') {
        return 2;
    }
    return 0;
}

bool applyOperator(mystl::Stack<double>& numStack, mystl::Stack<char>& opStack, std::string& errorMsg) {
    if (opStack.empty() || numStack.size() < 2) {
        errorMsg = "缺操作数或运算符";
        return false;
    }
    char op = opStack.pop();
    double rightVal = numStack.pop();
    double leftVal = numStack.pop();
    double result = 0.0;

    if (op == '+') {
        result = leftVal + rightVal;
    } else if (op == '-') {
        result = leftVal - rightVal;
    } else if (op == '*') {
        result = leftVal * rightVal;
    } else if (op == '/') {
        if (std::abs(rightVal) < 1e-12) {
            errorMsg = "除零错误";
            return false;
        }
        result = leftVal / rightVal;
    }
    numStack.push(result);
    return true;
}

bool evaluate(const std::string& expr, double& resultOut, std::string& errorMsg) {
    mystl::Stack<double> numStack;
    mystl::Stack<char> opStack;
    bool expectNum = true;
    int len = static_cast<int>(expr.size());
    int i = 0;

    while (i < len) {
        unsigned char ch = static_cast<unsigned char>(expr[i]);
        if (std::isspace(ch)) {
            ++i;
            continue;
        }

        if (std::isdigit(ch) || expr[i] == '.') {
            if (!expectNum) {
                errorMsg = "缺操作数或运算符";
                return false;
            }
            int start = i;
            int dotCount = 0;
            while (i < len && (std::isdigit(static_cast<unsigned char>(expr[i])) || expr[i] == '.')) {
                if (expr[i] == '.') {
                    ++dotCount;
                }
                ++i;
            }
            if (dotCount > 1) {
                errorMsg = "数字格式错误";
                return false;
            }
            numStack.push(std::stod(expr.substr(start, i - start)));
            expectNum = false;
        } else if (expr[i] == '(') {
            if (!expectNum) {
                errorMsg = "缺操作数或运算符";
                return false;
            }
            opStack.push('(');
            ++i;
        } else if (expr[i] == ')') {
            if (expectNum) {
                errorMsg = "缺操作数或运算符";
                return false;
            }
            bool matched = false;
            while (!opStack.empty()) {
                if (opStack.top() == '(') {
                    opStack.pop();
                    matched = true;
                    break;
                }
                if (!applyOperator(numStack, opStack, errorMsg)) {
                    return false;
                }
            }
            if (!matched) {
                errorMsg = "括号不匹配";
                return false;
            }
            expectNum = false;
            ++i;
        } else if (expr[i] == '+' || expr[i] == '-' || expr[i] == '*' || expr[i] == '/') {
            if (expectNum) {
                errorMsg = "缺操作数或运算符";
                return false;
            }
            int curPrec = getPrecedence(expr[i]);
            while (!opStack.empty() && opStack.top() != '(' && getPrecedence(opStack.top()) >= curPrec) {
                if (!applyOperator(numStack, opStack, errorMsg)) {
                    return false;
                }
            }
            opStack.push(expr[i]);
            expectNum = true;
            ++i;
        } else {
            errorMsg = "非法字符";
            return false;
        }
    }

    if (numStack.empty() && opStack.empty()) {
        errorMsg = "空表达式";
        return false;
    }
    if (expectNum) {
        errorMsg = "缺操作数或运算符";
        return false;
    }

    while (!opStack.empty()) {
        if (opStack.top() == '(') {
            errorMsg = "括号不匹配";
            return false;
        }
        if (!applyOperator(numStack, opStack, errorMsg)) {
            return false;
        }
    }

    resultOut = numStack.top();
    return true;
}

void testLine(const std::string& expr) {
    double value = 0.0;
    std::string errorMsg;
    if (evaluate(expr, value, errorMsg)) {
        std::cout << expr << " = " << value << "\n";
    } else {
        std::cout << expr << " -> " << errorMsg << "\n";
    }
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    std::cout << "=== 演示样例 ===\n";
    testLine("2 + 3 * (4 - 1)");
    testLine("8 / 4 / 2");
    testLine("10.5 + 0.5");
    testLine("1 / (2 - 2)");
    testLine("(1 + 2");
    testLine("3 +");
    testLine("2 + a");

    std::ifstream file("exp/exp1/data/expressions.txt");
    if (file.is_open()) {
        std::cout << "\n=== 文件测试 ===\n";
        std::string line;
        while (std::getline(file, line)) {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            if (!line.empty()) {
                testLine(line);
            }
        }
    }

    std::cout << "\n请输入表达式（输入 quit 退出）：\n";
    std::string input;
    while (std::cout << "> " && std::getline(std::cin, input)) {
        if (!input.empty() && input.back() == '\r') {
            input.pop_back();
        }
        if (input == "quit" || input == "exit") {
            break;
        }
        testLine(input);
    }

    return 0;
}
