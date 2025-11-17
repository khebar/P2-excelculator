#include "Spreadsheet.h"
#include "Queue.h"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <iomanip>

Spreadsheet::Spreadsheet(int r, int c) : rows(r), cols(c), maxHistorySize(100) {
    // Allocate 2D array
    grid = new Cell*[rows];
    for (int i = 0; i < rows; i++) {
        grid[i] = new Cell[cols];

        // Initialize cell addresses
        for (int j = 0; j < cols; j++) {
            grid[i][j].setCellAddress(makeAddress(i, j));
        }
    }

    evaluator = new FormulaEvaluator(this);
}

Spreadsheet::~Spreadsheet() {
    for (int i = 0; i < rows; i++) {
        delete[] grid[i];
    }
    delete[] grid;
    delete evaluator;
}

std::string Spreadsheet::makeAddress(int row, int col) const {
    std::string addr = "";

    // Convert column to letters (0=A, 25=Z)
    int c = col;
    while (c >= 0) {
        addr = char('A' + (c % 26)) + addr;
        c = c / 26 - 1;
    }

    // Add row number (1-based)
    addr += std::to_string(row + 1);

    return addr;
}

bool Spreadsheet::isValidAddress(const std::string& address) const {
    if (address.empty()) return false;

    size_t i = 0;
    // Parse column (letters)
    while (i < address.length() && isalpha(address[i])) {
        i++;
    }

    if (i == 0 || i == address.length()) return false;

    std::string colStr = address.substr(0, i);
    std::string rowStr = address.substr(i);

    // Parse row (numbers)
    for (char c : rowStr) {
        if (!isdigit(c)) return false;
    }

    // Convert to indices
    int col = 0;
    for (char c : colStr) {
        col = col * 26 + (toupper(c) - 'A' + 1);
    }
    col--; // Convert to 0-based

    int row = std::stoi(rowStr) - 1; // Convert to 0-based

    return row >= 0 && row < rows && col >= 0 && col < cols;
}

void Spreadsheet::parseAddress(const std::string& address, int& row, int& col) const {
    size_t i = 0;

    // Parse column
    std::string colStr = "";
    while (i < address.length() && isalpha(address[i])) {
        colStr += toupper(address[i]);
        i++;
    }

    std::string rowStr = address.substr(i);

    // Convert column to index
    col = 0;
    for (char c : colStr) {
        col = col * 26 + (c - 'A' + 1);
    }
    col--; // Convert to 0-based

    // Convert row to index
    row = std::stoi(rowStr) - 1; // Convert to 0-based
}

Cell* Spreadsheet::getCell(const std::string& address) {
    if (!isValidAddress(address)) {
        throw std::runtime_error("Bad Reference");
    }

    int row, col;
    parseAddress(address, row, col);
    return &grid[row][col];
}

double Spreadsheet::getCellValue(const std::string& address) {
    Cell* cell = getCell(address);

    if (cell->hasError()) {
        throw std::runtime_error("Cell has error");
    }

    if (cell->getType() == CellType::EMPTY) {
        return 0.0;
    }

    if (cell->getType() == CellType::STRING) {
        throw std::runtime_error("Value Error");
    }

    return cell->getNumericValue();
}

bool Spreadsheet::detectCircularDependency(const std::string& startCell,
                                          const std::string& targetCell,
                                          std::vector<std::string>& visited) {
    // Check if we've already visited this cell
    for (const auto& v : visited) {
        if (v == targetCell) {
            return true; // Circular dependency detected
        }
    }

    visited.push_back(targetCell);

    Cell* cell = getCell(targetCell);
    const std::vector<std::string>& deps = cell->getDependencies();

    for (const std::string& dep : deps) {
        if (dep == startCell) {
            return true; // Direct circular dependency
        }

        if (isValidAddress(dep)) {
            if (detectCircularDependency(startCell, dep, visited)) {
                return true;
            }
        }
    }

    visited.pop_back();
    return false;
}

bool Spreadsheet::detectCircularDependencyWithNewDeps(const std::string& address,
                                                     const std::vector<std::string>& newDependencies) {
    // Check if any of the new dependencies leads back to this cell
    for (const std::string& dep : newDependencies) {
        if (!isValidAddress(dep)) continue;

        // Direct circular dependency
        if (dep == address) {
            return true;
        }

        // Indirect circular dependency
        std::vector<std::string> visited;
        visited.push_back(address);

        if (detectCircularDependency(address, dep, visited)) {
            return true;
        }
    }

    return false;
}

void Spreadsheet::propagateError(const std::string& address, ErrorType errorType,
                                const std::string& sourceCell) {
    Cell* cell = getCell(address);

    // Set error on this cell
    if (errorType == ErrorType::CIRCULAR_DEPENDENCY) {
        cell->setError(ErrorType::CIRCULAR_DEPENDENCY, "Circular Dependency");
    } else {
        cell->setError(ErrorType::PROPAGATED_ERROR,
                      "Propagated Error from " + sourceCell);
    }

    // Propagate to dependents
    const std::vector<std::string>& dependents = cell->getDependents();
    for (const std::string& dependent : dependents) {
        if (isValidAddress(dependent)) {
            propagateError(dependent, ErrorType::PROPAGATED_ERROR, address);
        }
    }
}

void Spreadsheet::updateDependencies(const std::string& address) {
    Cell* cell = getCell(address);

    // Get current dependencies (these were already set by setDependencies)
    const std::vector<std::string>& currentDeps = cell->getDependencies();

    // Remove this cell from ALL cells' dependents lists (brute force cleanup)
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            grid[r][c].removeDependent(address);
        }
    }

    // Add this cell to the dependents list of current dependencies
    for (const std::string& dep : currentDeps) {
        if (isValidAddress(dep)) {
            Cell* depCell = getCell(dep);
            depCell->addDependent(address);
        }
    }
}

void Spreadsheet::recalculateDependents(const std::string& address) {
    Queue<std::string> toRecalculate;
    std::vector<std::string> processed;

    Cell* cell = getCell(address);
    const std::vector<std::string>& dependents = cell->getDependents();

    // Add all dependents to queue
    for (const std::string& dep : dependents) {
        toRecalculate.enqueue(dep);
    }

    while (!toRecalculate.isEmpty()) {
        std::string current = toRecalculate.front();
        toRecalculate.dequeue();

        // Skip if already processed
        bool alreadyProcessed = false;
        for (const auto& p : processed) {
            if (p == current) {
                alreadyProcessed = true;
                break;
            }
        }
        if (alreadyProcessed) continue;

        processed.push_back(current);

        if (!isValidAddress(current)) continue;

        Cell* currentCell = getCell(current);

        // If the cell we depend on has an error, propagate it
        bool dependencyHasError = false;
        const std::vector<std::string>& deps = currentCell->getDependencies();
        for (const std::string& dep : deps) {
            if (isValidAddress(dep)) {
                Cell* depCell = getCell(dep);
                if (depCell->hasError()) {
                    dependencyHasError = true;
                    propagateError(current, ErrorType::PROPAGATED_ERROR, dep);
                    break;
                }
            }
        }

        if (dependencyHasError) {
            // Add this cell's dependents to queue
            const std::vector<std::string>& currentDeps = currentCell->getDependents();
            for (const std::string& d : currentDeps) {
                toRecalculate.enqueue(d);
            }
            continue;
        }

        // Recalculate the cell
        if (currentCell->getType() == CellType::FORMULA) {
            try {
                currentCell->clearError();
                std::vector<std::string> newDeps;
                double result = evaluator->evaluate(currentCell->getRawContent(), newDeps);
                currentCell->setNumericValue(result);
                currentCell->setDependencies(newDeps);
            } catch (const std::exception& e) {
                currentCell->setError(ErrorType::ARITHMETIC_ERROR, e.what());
            }
        }

        // Add this cell's dependents to queue
        const std::vector<std::string>& currentDeps = currentCell->getDependents();
        for (const std::string& d : currentDeps) {
            toRecalculate.enqueue(d);
        }
    }
}

void Spreadsheet::setCell(const std::string& address, const std::string& content) {
    if (!isValidAddress(address)) {
        std::cout << address << " : Bad Reference" << std::endl;
        return;
    }

    // Save state for undo
    saveState();

    Cell* cell = getCell(address);

    // Clear previous error
    cell->clearError();

    // Empty content - clear the cell
    if (content.empty()) {
        // Remove from dependents
        updateDependencies(address);
        cell->clear();
        cell->setCellAddress(address);

        // Recalculate dependents
        recalculateDependents(address);
        return;
    }

    // Store raw content
    cell->setRawContent(content);

    // Determine type and parse content
    if (content[0] == '"') {
        // String value
        if (content.length() < 2 || content.back() != '"') {
            cell->setError(ErrorType::PARSE_ERROR, "Mismatched Quotes");
        } else {
            std::string strValue = content.substr(1, content.length() - 2);
            cell->setStringValue(strValue);
            cell->setType(CellType::STRING);
        }
    }
    else {
        // Try to parse as number
        bool isNumber = true;
        try {
            size_t pos;
            double value = std::stod(content, &pos);

            if (pos == content.length()) {
                // Pure number
                cell->setNumericValue(value);
                cell->setType(CellType::NUMBER);
            } else {
                isNumber = false;
            }
        } catch (...) {
            isNumber = false;
        }

        if (!isNumber) {
            // Must be a formula
            cell->setType(CellType::FORMULA);

            try {
                std::vector<std::string> dependencies;
                double result = evaluator->evaluate(content, dependencies);

                // Check for circular dependencies BEFORE setting them
                if (detectCircularDependencyWithNewDeps(address, dependencies)) {
                    cell->setError(ErrorType::CIRCULAR_DEPENDENCY, "Circular Dependency");
                    // Clear dependencies for this cell
                    cell->clearDependencies();
                    // Update the dependency graph
                    updateDependencies(address);
                    // Propagate error to dependents
                    propagateError(address, ErrorType::CIRCULAR_DEPENDENCY, address);
                    return;
                }

                cell->setNumericValue(result);
                cell->setDependencies(dependencies);

            } catch (const std::exception& e) {
                std::string errorMsg = e.what();

                if (errorMsg.find("Division by Zero") != std::string::npos) {
                    cell->setError(ErrorType::ARITHMETIC_ERROR, "Division by Zero");
                } else if (errorMsg.find("Bad Reference") != std::string::npos) {
                    cell->setError(ErrorType::BAD_REFERENCE, "Bad Reference");
                } else if (errorMsg.find("Value Error") != std::string::npos) {
                    cell->setError(ErrorType::VALUE_ERROR, "Value Error");
                } else if (errorMsg.find("Mismatched Parentheses") != std::string::npos ||
                          errorMsg.find("Invalid") != std::string::npos) {
                    cell->setError(ErrorType::PARSE_ERROR, errorMsg);
                } else if (errorMsg.find("SQRT") != std::string::npos ||
                          errorMsg.find("LOG") != std::string::npos ||
                          errorMsg.find("Factorial") != std::string::npos ||
                          errorMsg.find("Exponentiation") != std::string::npos) {
                    cell->setError(ErrorType::ARITHMETIC_ERROR, errorMsg);
                } else {
                    cell->setError(ErrorType::PARSE_ERROR, errorMsg);
                }
            }
        }
    }

    // Update dependency graph
    updateDependencies(address);

    // Recalculate all dependents
    recalculateDependents(address);
}

void Spreadsheet::clearCell(const std::string& address) {
    setCell(address, "");
}

void Spreadsheet::autoFill(const std::string& source, const std::string& rangeStart,
                          const std::string& rangeEnd) {
    if (!isValidAddress(source) || !isValidAddress(rangeStart) || !isValidAddress(rangeEnd)) {
        std::cout << "Bad Reference in AutoFill" << std::endl;
        return;
    }

    int srcRow, srcCol;
    parseAddress(source, srcRow, srcCol);

    int startRow, startCol;
    parseAddress(rangeStart, startRow, startCol);

    int endRow, endCol;
    parseAddress(rangeEnd, endRow, endCol);

    Cell* sourceCell = &grid[srcRow][srcCol];
    std::string content = sourceCell->getRawContent();

    // Fill the range
    for (int r = startRow; r <= endRow; r++) {
        for (int c = startCol; c <= endCol; c++) {
            if (r == srcRow && c == srcCol) continue; // Skip source

            std::string targetAddr = makeAddress(r, c);
            setCell(targetAddr, content);
        }
    }
}

void Spreadsheet::display() const {
    // Print column headers
    std::cout << "  ";
    for (int c = 0; c < cols; c++) {
        std::cout << " " << char('A' + c);
    }
    std::cout << std::endl;

    // Print rows
    for (int r = 0; r < rows; r++) {
        std::cout << (r + 1) << " ";

        for (int c = 0; c < cols; c++) {
            std::cout << " " << grid[r][c].getDisplayValue();
        }

        std::cout << std::endl;
    }
}

void Spreadsheet::displayErrors() const {
    std::vector<std::string> errorCells;

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (grid[r][c].hasError()) {
                std::string addr = makeAddress(r, c);
                std::string msg = grid[r][c].getErrorMessage();

                // Only show root errors, not propagated ones for cleaner output
                // Actually, show all errors as per the spec
                std::cout << addr << " : " << msg << std::endl;
            }
        }
    }
}

void Spreadsheet::saveState() {
    if (history.size() >= maxHistorySize) {
        history.erase(history.begin());
    }

    GridState state;
    state.cells.resize(rows);

    for (int r = 0; r < rows; r++) {
        state.cells[r].resize(cols);
        for (int c = 0; c < cols; c++) {
            state.cells[r][c] = grid[r][c];
        }
    }

    history.push_back(state);
}

bool Spreadsheet::undo() {
    if (history.empty()) {
        return false;
    }

    GridState state = history.back();
    history.pop_back();

    // Restore state
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            grid[r][c] = state.cells[r][c];
        }
    }

    return true;
}

double Spreadsheet::evaluateAggregateFunction(const std::string& function,
                                             const std::vector<std::string>& tokens,
                                             std::vector<std::string>& dependencies) {
    std::string upper = function;
    std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);

    if (tokens.size() < 4) {
        throw std::runtime_error("Invalid function syntax");
    }

    // Expected format: FUNC(A1:B2) or FUNC(A1,B1,C1)
    // tokens: ["FUNC", "(", "A1", ":", "B2", ")"] or ["FUNC", "(", "A1", ",", "B1", ")"]

    std::vector<double> values;

    // Check if it's a range (contains :)
    bool isRange = false;
    for (const auto& token : tokens) {
        if (token == ":") {
            isRange = true;
            break;
        }
    }

    if (isRange) {
        // Parse range
        size_t colonPos = 0;
        for (size_t i = 0; i < tokens.size(); i++) {
            if (tokens[i] == ":") {
                colonPos = i;
                break;
            }
        }

        std::string start = tokens[colonPos - 1];
        std::string end = tokens[colonPos + 1];

        int startRow, startCol, endRow, endCol;
        parseAddress(start, startRow, startCol);
        parseAddress(end, endRow, endCol);

        for (int r = startRow; r <= endRow; r++) {
            for (int c = startCol; c <= endCol; c++) {
                std::string addr = makeAddress(r, c);
                dependencies.push_back(addr);

                Cell* cell = &grid[r][c];
                if (cell->getType() == CellType::NUMBER || cell->getType() == CellType::FORMULA) {
                    if (!cell->hasError()) {
                        values.push_back(cell->getNumericValue());
                    }
                }
            }
        }
    } else {
        // Parse comma-separated list
        for (size_t i = 2; i < tokens.size(); i++) {
            if (tokens[i] == "," || tokens[i] == "(" || tokens[i] == ")") {
                continue;
            }

            dependencies.push_back(tokens[i]);
            double val = getCellValue(tokens[i]);
            values.push_back(val);
        }
    }

    if (values.empty()) {
        return 0.0;
    }

    if (upper == "SUM") {
        double sum = 0.0;
        for (double v : values) {
            sum += v;
        }
        return sum;
    }

    if (upper == "AVG") {
        double sum = 0.0;
        for (double v : values) {
            sum += v;
        }
        return sum / values.size();
    }

    throw std::runtime_error("Unknown aggregate function");
}
