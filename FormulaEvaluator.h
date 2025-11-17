#ifndef FORMULA_EVALUATOR_H
#define FORMULA_EVALUATOR_H

#include <string>
#include <vector>
#include <map>

class Spreadsheet; // Forward declaration

class FormulaEvaluator {
private:
    Spreadsheet* spreadsheet;

    // Helper methods
    bool isOperator(char c) const;
    bool isOperator(const std::string& token) const;
    int getPrecedence(char op) const;
    int getPrecedence(const std::string& op) const;
    bool isRightAssociative(char op) const;
    bool isNumber(const std::string& str) const;
    bool isCellReference(const std::string& str) const;
    bool isConstant(const std::string& str) const;
    bool isFunction(const std::string& str) const;

    std::vector<std::string> tokenize(const std::string& formula);
    std::vector<std::string> infixToPostfix(const std::vector<std::string>& tokens);
    double evaluatePostfix(const std::vector<std::string>& postfix,
                          std::vector<std::string>& dependencies);

    double getConstantValue(const std::string& constant) const;
    double applyOperator(const std::string& op, double a, double b);
    double applyFunction(const std::string& func, double arg);

public:
    FormulaEvaluator(Spreadsheet* sheet);

    // Evaluate a formula and return the result
    // Also fills the dependencies vector with cell references found in the formula
    double evaluate(const std::string& formula, std::vector<std::string>& dependencies);
};

#endif // FORMULA_EVALUATOR_H
