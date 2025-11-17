#ifndef SPREADSHEET_H
#define SPREADSHEET_H

#include "Cell.h"
#include "FormulaEvaluator.h"
#include <string>
#include <vector>
#include <map>

class Spreadsheet {
private:
    int rows;
    int cols;
    Cell** grid;  // 2D array of cells
    FormulaEvaluator* evaluator;

    // For Undo functionality
    struct GridState {
        std::vector<std::vector<Cell>> cells;
    };
    std::vector<GridState> history;
    int maxHistorySize;

    // Helper methods
    bool isValidAddress(const std::string& address) const;
    void parseAddress(const std::string& address, int& row, int& col) const;
    std::string makeAddress(int row, int col) const;

    void updateDependencies(const std::string& address);
    void recalculateDependents(const std::string& address);

    bool detectCircularDependency(const std::string& startCell,
                                 const std::string& targetCell,
                                 std::vector<std::string>& visited);

    bool detectCircularDependencyWithNewDeps(const std::string& address,
                                            const std::vector<std::string>& newDependencies);

    void propagateError(const std::string& address, ErrorType errorType,
                       const std::string& sourceCell);

    void saveState();

public:
    Spreadsheet(int r, int c);
    ~Spreadsheet();

    void setCell(const std::string& address, const std::string& content);
    void clearCell(const std::string& address);

    Cell* getCell(const std::string& address);
    double getCellValue(const std::string& address);

    void autoFill(const std::string& source, const std::string& rangeStart,
                 const std::string& rangeEnd);

    void display() const;
    void displayErrors() const;

    bool undo();

    // For FormulaEvaluator to access cells
    double evaluateAggregateFunction(const std::string& function,
                                    const std::vector<std::string>& tokens,
                                    std::vector<std::string>& dependencies);

    friend class FormulaEvaluator;
};

#endif // SPREADSHEET_H
