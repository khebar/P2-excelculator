#ifndef CELL_H
#define CELL_H

#include <string>
#include <vector>

enum class CellType {
    EMPTY,
    NUMBER,
    STRING,
    FORMULA
};

enum class ErrorType {
    NONE,
    PARSE_ERROR,           // خطای فرمت ورودی
    ARITHMETIC_ERROR,      // تقسیم بر صفر و غیره
    CIRCULAR_DEPENDENCY,   // وابستگی دورانی
    BAD_REFERENCE,        // ارجاع نامعتبر (خارج از محدوده)
    VALUE_ERROR,          // ارجاع به مقدار متنی در عملیات ریاضی
    PROPAGATED_ERROR      // خطای منتشر شده از سلول دیگر
};

class Cell {
private:
    std::string rawContent;        // محتوای خام ورودی
    double numericValue;           // مقدار عددی محاسبه شده
    std::string stringValue;       // مقدار متنی
    CellType type;
    ErrorType error;
    std::string errorMessage;
    std::vector<std::string> dependencies;  // سلول‌هایی که این سلول به آنها وابسته است
    std::vector<std::string> dependents;    // سلول‌هایی که به این سلول وابسته‌اند
    bool isBeingEvaluated;         // برای تشخیص وابستگی دورانی
    std::string cellAddress;       // آدرس سلول (مثلاً A1)

public:
    Cell();

    void setRawContent(const std::string& content);
    std::string getRawContent() const;

    void setNumericValue(double value);
    double getNumericValue() const;

    void setStringValue(const std::string& value);
    std::string getStringValue() const;

    void setType(CellType t);
    CellType getType() const;

    void setError(ErrorType err, const std::string& msg = "");
    ErrorType getError() const;
    std::string getErrorMessage() const;
    bool hasError() const;
    void clearError();

    void setDependencies(const std::vector<std::string>& deps);
    std::vector<std::string> getDependencies() const;
    void clearDependencies();

    void addDependent(const std::string& cellAddr);
    void removeDependent(const std::string& cellAddr);
    std::vector<std::string> getDependents() const;
    void clearDependents();

    void setBeingEvaluated(bool value);
    bool getBeingEvaluated() const;

    void setCellAddress(const std::string& addr);
    std::string getCellAddress() const;

    void clear();

    std::string getDisplayValue() const;
};

#endif // CELL_H
