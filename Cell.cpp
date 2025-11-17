#include "Cell.h"
#include <sstream>
#include <iomanip>

Cell::Cell()
    : rawContent(""), numericValue(0.0), stringValue(""),
      type(CellType::EMPTY), error(ErrorType::NONE),
      errorMessage(""), isBeingEvaluated(false), cellAddress("") {
}

void Cell::setRawContent(const std::string& content) {
    rawContent = content;
}

std::string Cell::getRawContent() const {
    return rawContent;
}

void Cell::setNumericValue(double value) {
    numericValue = value;
}

double Cell::getNumericValue() const {
    return numericValue;
}

void Cell::setStringValue(const std::string& value) {
    stringValue = value;
}

std::string Cell::getStringValue() const {
    return stringValue;
}

void Cell::setType(CellType t) {
    type = t;
}

CellType Cell::getType() const {
    return type;
}

void Cell::setError(ErrorType err, const std::string& msg) {
    error = err;
    errorMessage = msg;
}

ErrorType Cell::getError() const {
    return error;
}

std::string Cell::getErrorMessage() const {
    return errorMessage;
}

bool Cell::hasError() const {
    return error != ErrorType::NONE;
}

void Cell::clearError() {
    error = ErrorType::NONE;
    errorMessage = "";
}

void Cell::setDependencies(const std::vector<std::string>& deps) {
    dependencies = deps;
}

std::vector<std::string> Cell::getDependencies() const {
    return dependencies;
}

void Cell::clearDependencies() {
    dependencies.clear();
}

void Cell::addDependent(const std::string& cellAddr) {
    // Check if already exists
    for (const auto& dep : dependents) {
        if (dep == cellAddr) return;
    }
    dependents.push_back(cellAddr);
}

void Cell::removeDependent(const std::string& cellAddr) {
    for (auto it = dependents.begin(); it != dependents.end(); ++it) {
        if (*it == cellAddr) {
            dependents.erase(it);
            return;
        }
    }
}

std::vector<std::string> Cell::getDependents() const {
    return dependents;
}

void Cell::clearDependents() {
    dependents.clear();
}

void Cell::setBeingEvaluated(bool value) {
    isBeingEvaluated = value;
}

bool Cell::getBeingEvaluated() const {
    return isBeingEvaluated;
}

void Cell::setCellAddress(const std::string& addr) {
    cellAddress = addr;
}

std::string Cell::getCellAddress() const {
    return cellAddress;
}

void Cell::clear() {
    rawContent = "";
    numericValue = 0.0;
    stringValue = "";
    type = CellType::EMPTY;
    error = ErrorType::NONE;
    errorMessage = "";
    dependencies.clear();
    // Note: we don't clear dependents here as other cells may still depend on this
    isBeingEvaluated = false;
}

std::string Cell::getDisplayValue() const {
    if (hasError()) {
        return "#ERR";
    }

    if (type == CellType::EMPTY) {
        return "-";
    }

    if (type == CellType::STRING) {
        return stringValue;
    }

    if (type == CellType::NUMBER || type == CellType::FORMULA) {
        std::ostringstream oss;

        // Check if the number is an integer
        if (numericValue == static_cast<int>(numericValue)) {
            oss << static_cast<int>(numericValue);
        } else {
            oss << std::fixed << std::setprecision(2) << numericValue;
        }

        return oss.str();
    }

    return "-";
}
