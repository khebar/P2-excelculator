#include "FormulaEvaluator.h"
#include "Spreadsheet.h"
#include "Stack.h"
#include <cctype>
#include <cmath>
#include <stdexcept>
#include <sstream>
#include <algorithm>

FormulaEvaluator::FormulaEvaluator(Spreadsheet* sheet) : spreadsheet(sheet) {}

bool FormulaEvaluator::isOperator(char c) const {
    return c == '+' || c == '-' || c == '*' || c == '/' || c == '^' || c == '!';
}

bool FormulaEvaluator::isOperator(const std::string& token) const {
    return token == "+" || token == "-" || token == "*" || token == "/" ||
           token == "^" || token == "!";
}

int FormulaEvaluator::getPrecedence(char op) const {
    if (op == '!') return 4;
    if (op == '^') return 3;
    if (op == '*' || op == '/') return 2;
    if (op == '+' || op == '-') return 1;
    return 0;
}

int FormulaEvaluator::getPrecedence(const std::string& op) const {
    if (op == "!") return 4;
    if (op == "^") return 3;
    if (op == "*" || op == "/") return 2;
    if (op == "+" || op == "-") return 1;
    return 0;
}

bool FormulaEvaluator::isRightAssociative(char op) const {
    return op == '^';
}

bool FormulaEvaluator::isNumber(const std::string& str) const {
    if (str.empty()) return false;

    size_t start = 0;
    if (str[0] == '-' || str[0] == '+') {
        if (str.length() == 1) return false;
        start = 1;
    }

    bool hasDecimal = false;
    for (size_t i = start; i < str.length(); i++) {
        if (str[i] == '.') {
            if (hasDecimal) return false;
            hasDecimal = true;
        } else if (!isdigit(str[i])) {
            return false;
        }
    }

    return true;
}

bool FormulaEvaluator::isCellReference(const std::string& str) const {
    if (str.empty()) return false;

    size_t i = 0;
    // Must start with letters (column)
    while (i < str.length() && isalpha(str[i])) {
        i++;
    }

    if (i == 0 || i == str.length()) return false;

    // Rest must be digits (row)
    while (i < str.length()) {
        if (!isdigit(str[i])) return false;
        i++;
    }

    return true;
}

bool FormulaEvaluator::isConstant(const std::string& str) const {
    std::string upper = str;
    std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);
    return upper == "PI" || upper == "EN" || upper == "E";
}

bool FormulaEvaluator::isFunction(const std::string& str) const {
    std::string upper = str;
    std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);
    return upper == "SIN" || upper == "COS" || upper == "TAN" ||
           upper == "LOG" || upper == "SQRT" || upper == "SUM" || upper == "AVG";
}

double FormulaEvaluator::getConstantValue(const std::string& constant) const {
    std::string upper = constant;
    std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);

    if (upper == "PI") return 3.14159265358979323846;
    if (upper == "EN" || upper == "E") return 2.71828182845904523536;

    throw std::runtime_error("Unknown constant: " + constant);
}

std::vector<std::string> FormulaEvaluator::tokenize(const std::string& formula) {
    std::vector<std::string> tokens;
    std::string current = "";

    for (size_t i = 0; i < formula.length(); i++) {
        char c = formula[i];

        // Skip whitespace
        if (isspace(c)) {
            if (!current.empty()) {
                tokens.push_back(current);
                current = "";
            }
            continue;
        }

        // Handle parentheses
        if (c == '(' || c == ')') {
            if (!current.empty()) {
                tokens.push_back(current);
                current = "";
            }
            tokens.push_back(std::string(1, c));
            continue;
        }

        // Handle operators
        if (isOperator(c)) {
            // First, save current token if any
            bool hasCurrentToken = !current.empty();
            if (hasCurrentToken) {
                tokens.push_back(current);
                current = "";
            }

            // Check for unary minus/plus
            if ((c == '-' || c == '+') &&
                (tokens.empty() || tokens.back() == "(" || isOperator(tokens.back()))) {
                // This is a unary operator, include it in the next token
                current += c;
            } else {
                tokens.push_back(std::string(1, c));
            }
            continue;
        }

        // Handle commas (for function arguments)
        if (c == ',' || c == ':') {
            if (!current.empty()) {
                tokens.push_back(current);
                current = "";
            }
            tokens.push_back(std::string(1, c));
            continue;
        }

        // Build current token
        current += c;
    }

    if (!current.empty()) {
        tokens.push_back(current);
    }

    return tokens;
}

std::vector<std::string> FormulaEvaluator::infixToPostfix(const std::vector<std::string>& tokens) {
    std::vector<std::string> postfix;
    Stack<std::string> operators;

    for (size_t i = 0; i < tokens.size(); i++) {
        const std::string& token = tokens[i];

        // Skip commas and colons - they're handled in function processing
        if (token == "," || token == ":") {
            continue;
        }

        // Number, cell reference, or constant
        if (isNumber(token) || isCellReference(token) || isConstant(token)) {
            postfix.push_back(token);
        }
        // Function
        else if (isFunction(token)) {
            operators.push(token);
        }
        // Left parenthesis
        else if (token == "(") {
            operators.push(token);
        }
        // Right parenthesis
        else if (token == ")") {
            while (!operators.isEmpty() && operators.top() != "(") {
                postfix.push_back(operators.top());
                operators.pop();
            }

            if (operators.isEmpty()) {
                throw std::runtime_error("Mismatched Parentheses");
            }

            operators.pop(); // Remove '('

            // If top is a function, pop it to output
            if (!operators.isEmpty() && isFunction(operators.top())) {
                postfix.push_back(operators.top());
                operators.pop();
            }
        }
        // Operator
        else if (isOperator(token)) {
            while (!operators.isEmpty() &&
                   operators.top() != "(" &&
                   isOperator(operators.top()) &&
                   (getPrecedence(operators.top()) > getPrecedence(token) ||
                    (getPrecedence(operators.top()) == getPrecedence(token) &&
                     !isRightAssociative(token[0])))) {
                postfix.push_back(operators.top());
                operators.pop();
            }
            operators.push(token);
        }
        else {
            throw std::runtime_error("Invalid token: " + token);
        }
    }

    while (!operators.isEmpty()) {
        if (operators.top() == "(" || operators.top() == ")") {
            throw std::runtime_error("Mismatched Parentheses");
        }
        postfix.push_back(operators.top());
        operators.pop();
    }

    return postfix;
}

double FormulaEvaluator::applyOperator(const std::string& op, double a, double b) {
    if (op == "+") return a + b;
    if (op == "-") return a - b;
    if (op == "*") return a * b;
    if (op == "/") {
        if (b == 0.0) {
            throw std::runtime_error("Division by Zero");
        }
        return a / b;
    }
    if (op == "^") {
        if (a < 0 && floor(b) != b) {
            throw std::runtime_error("Invalid Exponentiation for Negative Base");
        }
        return pow(a, b);
    }

    throw std::runtime_error("Unknown operator: " + op);
}

double FormulaEvaluator::applyFunction(const std::string& func, double arg) {
    std::string upper = func;
    std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);

    if (upper == "SIN") return sin(arg);
    if (upper == "COS") return cos(arg);
    if (upper == "TAN") return tan(arg);
    if (upper == "LOG") {
        if (arg <= 0) {
            throw std::runtime_error("Invalid Argument for LOG");
        }
        return log(arg);
    }
    if (upper == "SQRT") {
        if (arg < 0) {
            throw std::runtime_error("Invalid Argument for SQRT (Negative Number)");
        }
        return sqrt(arg);
    }

    throw std::runtime_error("Unknown function: " + func);
}

double FormulaEvaluator::evaluatePostfix(const std::vector<std::string>& postfix,
                                        std::vector<std::string>& dependencies) {
    Stack<double> values;

    for (const std::string& token : postfix) {
        if (isNumber(token)) {
            values.push(std::stod(token));
        }
        else if (isConstant(token)) {
            values.push(getConstantValue(token));
        }
        else if (isCellReference(token)) {
            dependencies.push_back(token);
            double cellValue = spreadsheet->getCellValue(token);
            values.push(cellValue);
        }
        else if (isFunction(token)) {
            if (values.isEmpty()) {
                throw std::runtime_error("Invalid Expression");
            }
            double arg = values.top();
            values.pop();
            values.push(applyFunction(token, arg));
        }
        else if (token == "!") {
            // Factorial (unary postfix operator)
            if (values.isEmpty()) {
                throw std::runtime_error("Invalid Expression");
            }
            double val = values.top();
            values.pop();

            if (val < 0 || floor(val) != val) {
                throw std::runtime_error("Factorial Defined Only for Non-negative Integers");
            }

            int n = static_cast<int>(val);
            double result = 1;
            for (int i = 2; i <= n; i++) {
                result *= i;
            }
            values.push(result);
        }
        else if (isOperator(token)) {
            if (values.size() < 2) {
                throw std::runtime_error("Invalid Operator Sequence");
            }

            double b = values.top();
            values.pop();
            double a = values.top();
            values.pop();

            values.push(applyOperator(token, a, b));
        }
        else {
            throw std::runtime_error("Unknown token in postfix: " + token);
        }
    }

    if (values.size() != 1) {
        throw std::runtime_error("Invalid Expression");
    }

    return values.top();
}

double FormulaEvaluator::evaluate(const std::string& formula,
                                  std::vector<std::string>& dependencies) {
    dependencies.clear();

    try {
        std::vector<std::string> tokens = tokenize(formula);

        if (tokens.empty()) {
            throw std::runtime_error("Empty Formula");
        }

        // Check for special functions like SUM, AVG that take ranges
        if (!tokens.empty() && isFunction(tokens[0])) {
            std::string func = tokens[0];
            std::string upper = func;
            std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);

            if (upper == "SUM" || upper == "AVG") {
                // Parse range: SUM(A1:B5) or SUM(A1,B1,C1)
                return spreadsheet->evaluateAggregateFunction(func, tokens, dependencies);
            }
        }

        std::vector<std::string> postfix = infixToPostfix(tokens);
        return evaluatePostfix(postfix, dependencies);

    } catch (const std::exception& e) {
        throw;
    }
}
