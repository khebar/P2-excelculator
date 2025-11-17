#include <bits/stdc++.h> 
using namespace std; 
 
struct CellAddress { 
    int row = -1; 
    int col = -1; 
    bool valid() const { return row >= 0 && col >= 0; } 
}; 
 
static string trim(const string &s) { 
    size_t start = s.find_first_not_of(" \t\n\r"); 
    if (start == string::npos) return ""; 
    size_t end = s.find_last_not_of(" \t\n\r"); 
    return s.substr(start, end - start + 1); 
} 
 
static CellAddress parseAddressToken(const string &token) { 
    string trimmed = trim(token); 
    if (trimmed.empty()) return CellAddress(); 
    string letters; 
    string digits; 
    for (char ch : trimmed) { 
        if (isalpha(static_cast<unsigned char>(ch))) { 
            if (!digits.empty()) return CellAddress(); 
            letters.push_back(toupper(ch)); 
        } else if (isdigit(static_cast<unsigned char>(ch))) { 
            digits.push_back(ch); 
        } else { 
            return CellAddress(); 
        } 
    } 
    if (letters.empty() || digits.empty()) return CellAddress(); 
    int col = letters[0] - 'A'; 
    int row = stoi(digits) - 1; 
    return CellAddress{row, col}; 
} 
 
class ArrayStackDouble { 
private: 
    vector<double> data; 
public: 
    void push(double value) { data.push_back(value); } 
    void pop() { data.pop_back(); } 
    double &top() { return data.back(); } 
    bool empty() const { return data.empty(); } 
    size_t size() const { return data.size(); } 
}; 
 
class ArrayStackChar { 
private: 
    vector<char> data; 
public: 
    void push(char value) { data.push_back(value); } 
    void pop() { data.pop_back(); } 
    char top() const { return data.back(); } 
    bool empty() const { return data.empty(); } 
    size_t size() const { return data.size(); } 
}; 
 
class CircularQueueInt { 
private: 
    vector<int> buffer; 
    size_t head = 0; 
    size_t tail = 0; 
    size_t count = 0; 
public: 
    CircularQueueInt(size_t cap = 1) { buffer.resize(max<size_t>(cap, 1)); } 
    bool empty() const { return count == 0; } 
    void ensureCapacity() { 
        if (count == buffer.size()) { 
            size_t newCap = buffer.size() * 2; 
            vector<int> newBuf(newCap); 
            for (size_t i = 0; i < count; ++i) { 
                newBuf[i] = buffer[(head + i) % buffer.size()]; 
            } 
            buffer.swap(newBuf); 
            head = 0; 
            tail = count; 
        } 
    } 
    void enqueue(int value) { 
        ensureCapacity(); 
        buffer[tail] = value; 
        tail = (tail + 1) % buffer.size(); 
        ++count; 
    } 
    int dequeue() { 
        if (count == 0) throw runtime_error("queue empty"); 
        int value = buffer[head]; 
        head = (head + 1) % buffer.size(); 
        --count; 
        return value; 
    } 
}; 
 
struct CellError { 
    bool hasError = false; 
    string message; 
}; 
 
enum class CellKind { 
    EMPTY, 
    NUMBER, 
    TEXT, 
    FORMULA 
}; 
 
struct Cell { 
    CellKind kind = CellKind::EMPTY; 
    string raw; // raw content for formula or string 
    double numericValue = 0.0; 
    string textValue; 
    vector<int> dependencies; // indices 
    vector<int> dependents; 
    CellError error; 
    bool evaluated = false; 
    bool processing = false; 
}; 
 
class FormulaEvaluator { 
public: 
    struct ResolveResult { 
        bool ok = false; 
        double value = 0.0; 
        string errorMessage; 
        bool hasError = false; 
    }; 
    using Resolver = function<ResolveResult(const string &)>; 
 
    bool evaluate(const string &expr, Resolver resolver, double &result, string &errorMessage) { 
        vector<Token> postfix; 
        if (!toPostfix(expr, postfix, errorMessage)) { 
            return false; 
        } 
        ArrayStackDouble valueStack; 
        for (const Token &tok : postfix) { 
            if (tok.type == TokenType::NUMBER) { 
                valueStack.push(tok.numberValue); 
            } else if (tok.type == TokenType::CONSTANT) { 
                valueStack.push(tok.numberValue); 
            } else if (tok.type == TokenType::CELL) { 
                auto resolved = resolver(tok.textValue); 
                if (!resolved.ok) { 
                    errorMessage = resolved.errorMessage.empty() ? string("Bad Reference") : resolved.errorMessage; 
                    return false; 
                } 
                if (resolved.hasError) { 
                    errorMessage = resolved.errorMessage; 
                    return false; 
                } 
                valueStack.push(resolved.value); 
            } else if (tok.type == TokenType::OPERATOR) { 
                if (valueStack.size() < 2) { 
                    errorMessage = "Missing Operand"; 
                    return false; 
                } 
                double b = valueStack.top(); 
                valueStack.pop(); 
                double a = valueStack.top(); 
                valueStack.pop(); 
                double res = 0.0; 
                switch (tok.op) { 
                    case '+': res = a + b; break; 
                    case '-': res = a - b; break; 
                    case '*': res = a * b; break; 
                    case '/': 
                        if (fabs(b) < 1e-12) { 
                            errorMessage = "Division by Zero"; 
                            return false; 
                        } 
                        res = a / b; 
                        break; 
                    default: 
                        errorMessage = "Invalid Operator"; 
                        return false; 
                } 
                valueStack.push(res); 
            } 
        } 
        if (valueStack.size() != 1) { 
            errorMessage = "Invalid Expression"; 
            return false; 
        } 
        result = valueStack.top(); 
        return true; 
    } 
 
private: 
    enum class TokenType { NUMBER, CELL, CONSTANT, OPERATOR }; 
    struct Token { 
        TokenType type; 
        double numberValue = 0.0; 
        char op = 0; 
        string textValue; 
    }; 
 
    int precedence(char op) { 
        if (op == '+' || op == '-') return 1; 
        if (op == '*' || op == '/') return 2; 
        return 0; 
    } 
 
    bool toPostfix(const string &expr, vector<Token> &output, string &errorMessage) { 
        ArrayStackChar opStack; 
        bool expectOperand = true; 
        for (size_t i = 0; i < expr.size();) { 
            char ch = expr[i]; 
            if (isspace(static_cast<unsigned char>(ch))) { 
                ++i; 
                continue; 
            } 
            if (isdigit(static_cast<unsigned char>(ch)) || ch == '.') { 
                size_t j = i; 
                bool hasDigit = false; 
                while (j < expr.size() && (isdigit(static_cast<unsigned char>(expr[j])) || expr[j] == '.')) { 
                    if (isdigit(static_cast<unsigned char>(expr[j]))) hasDigit = true; 
                    ++j; 
                } 
                if (!hasDigit) { 
                    errorMessage = "Invalid Number"; 
                    return false; 
                } 
                double val = stod(expr.substr(i, j - i)); 
                output.push_back(Token{TokenType::NUMBER, val}); 
                expectOperand = false; 
                i = j; 
                continue; 
            } 
            if (isalpha(static_cast<unsigned char>(ch))) { 
                size_t j = i; 
                string letters; 
                while (j < expr.size() && isalpha(static_cast<unsigned char>(expr[j]))) { 
                    letters.push_back(toupper(expr[j])); 
                    ++j; 
                } 
                if (letters == "PI") { 
                    output.push_back(Token{TokenType::CONSTANT, 3.14159}); 
                    expectOperand = false; 
                } else if (letters == "EN") { 
                    output.push_back(Token{TokenType::CONSTANT, 2.71828}); 
                    expectOperand = false; 
                } else { 
                    string digits; 
                    while (j < expr.size() && isdigit(static_cast<unsigned char>(expr[j]))) { 
                        digits.push_back(expr[j]); 
                        ++j; 
                    } 
                    if (digits.empty()) { 
                        errorMessage = "Invalid Reference"; 
                        return false; 
                    } 
                    output.push_back(Token{TokenType::CELL, 0.0, 0, letters + digits}); 
                    expectOperand = false; 
                } 
                i = j; 
                continue; 
            } 
            if (ch == '+' || ch == '-' || ch == '*' || ch == '/') { 
                if (expectOperand) { 
                    if (ch == '+' || ch == '-') { 
                        output.push_back(Token{TokenType::NUMBER, 0.0}); 
                        expectOperand = true; 
                    } else { 
                        errorMessage = "Invalid Operator Sequence"; 
                        return false; 
                    } 
                } 
                while (!opStack.empty() && precedence(opStack.top()) >= precedence(ch)) { 
                    char topOp = opStack.top(); 
                    opStack.pop(); 
                    output.push_back(Token{TokenType::OPERATOR, 0.0, topOp}); 
                } 
                opStack.push(ch); 
                expectOperand = true; 
                ++i; 
                continue; 
            } 
            if (ch == '(') { 
                opStack.push(ch); 
                expectOperand = true; 
                ++i; 
                continue; 
            } 
            if (ch == ')') { 
                bool found = false; 
                while (!opStack.empty()) { 
                    char topOp = opStack.top(); 
                    opStack.pop(); 
                    if (topOp == '(') { 
                        found = true; 
                        break; 
                    } 
                    output.push_back(Token{TokenType::OPERATOR, 0.0, topOp}); 
                } 
                if (!found) { 
                    errorMessage = "Mismatched Parentheses"; 
                    return false; 
                } 
                expectOperand = false; 
                ++i; 
                continue; 
            } 
            errorMessage = "Invalid Character"; 
            return false; 
        } 
        while (!opStack.empty()) { 
            char topOp = opStack.top(); 
            opStack.pop(); 
            if (topOp == '(') { 
                errorMessage = "Mismatched Parentheses"; 
                return false; 
            } 
            output.push_back(Token{TokenType::OPERATOR, 0.0, topOp}); 
        } 
        if (expectOperand) { 
            errorMessage = "Missing Operand"; 
            return false; 
        } 
        return true; 
    } 
}; 
 
struct SpreadsheetConfig { 
    int rows; 
    int cols; 
}; 
 
class Spreadsheet { 
public: 
    Spreadsheet(int rows, int cols) : config{rows, cols} { 
        cells.resize(rows * cols); 
    } 
 
    bool isInside(const CellAddress &addr) const { return isValidAddress(addr); } 
 
    void setCell(const CellAddress &addr, const string &content) { 
        if (!isValidAddress(addr)) return; 
        Cell &cell = at(addr); 
        string trimmed = trim(content); 
        if (trimmed.empty()) { 
            cell = Cell(); 
            return; 
        } 
        if (trimmed.front() == '"' && trimmed.back() == '"' && trimmed.size() >= 2) { 
            cell = Cell(); 
            cell.kind = CellKind::TEXT; 
            cell.textValue = trimmed.substr(1, trimmed.size() - 2); 
            cell.raw = cell.textValue; 
        } else if (isPureNumber(trimmed)) { 
            cell = Cell(); 
            cell.kind = CellKind::NUMBER; 
            cell.numericValue = stod(trimmed); 
            cell.raw = trimmed; 
        } else { 
            cell = Cell(); 
            cell.kind = CellKind::FORMULA; 
            cell.raw = trimmed; 
        } 
    } 
 
    bool handleFill(const string &command) { 
        size_t start = command.find('('); 
        size_t end = command.rfind(')'); 
        if (start == string::npos || end == string::npos || end <= start) return false; 
        string inside = command.substr(start + 1, end - start - 1); 
        vector<string> parts = split(inside, ','); 
        if (parts.size() != 2) return false; 
        CellAddress source = parseAddressToken(trim(parts[0])); 
        vector<string> rangeParts = split(parts[1], ':'); 
        if (rangeParts.size() != 2) return false; 
        CellAddress startAddr = parseAddressToken(trim(rangeParts[0])); 
        CellAddress endAddr = parseAddressToken(trim(rangeParts[1])); 
        if (!source.valid() || !startAddr.valid() || !endAddr.valid()) return false; 
        if (!isValidAddress(source) || !isValidAddress(startAddr) || !isValidAddress(endAddr)) return false; 
        int r1 = min(startAddr.row, endAddr.row); 
        int r2 = max(startAddr.row, endAddr.row); 
        int c1 = min(startAddr.col, endAddr.col); 
        int c2 = max(startAddr.col, endAddr.col); 
        Cell sourceCell = at(source); 
        for (int r = r1; r <= r2; ++r) { 
            for (int c = c1; c <= c2; ++c) { 
                CellAddress target{r, c}; 
                copyContent(sourceCell, at(target)); 
            } 
        } 
        return true; 
    } 
 
    void recompute() { 
        for (Cell &cell : cells) { 
            cell.dependencies.clear(); 
            cell.dependents.clear(); 
            cell.error = CellError(); 
            cell.evaluated = false; 
            cell.processing = false; 
        } 
        buildDependencies(); 
        detectCircularDependencies(); 
        evaluateCells(); 
    } 
 
    void print() const { 
        for (int c = 0; c < config.cols; ++c) { 
            cout << static_cast<char>('A' + c); 
            if (c + 1 < config.cols) cout << ' '; 
        } 
        cout << '\n'; 
        for (int r = 0; r < config.rows; ++r) { 
            cout << (r + 1) << ' '; 
            for (int c = 0; c < config.cols; ++c) { 
                const Cell &cell = cells[r * config.cols + c]; 
                cout << renderCell(cell); 
                if (c + 1 < config.cols) cout << ' '; 
            } 
            cout << '\n'; 
        } 
        vector<pair<string, string>> errors; 
        for (int r = 0; r < config.rows; ++r) { 
            for (int c = 0; c < config.cols; ++c) { 
                const Cell &cell = cells[r * config.cols + c]; 
                if (cell.error.hasError) { 
                    errors.push_back({addressToString({r, c}), cell.error.message}); 
                } 
            } 
        } 
        for (auto &entry : errors) { 
            cout << entry.first << " : " << entry.second << '\n'; 
        } 
    } 
 
private: 
    SpreadsheetConfig config; 
    vector<Cell> cells; 
    FormulaEvaluator evaluator; 
 
    string renderCell(const Cell &cell) const { 
        if (cell.error.hasError) return "!ERR"; 
        if (cell.kind == CellKind::EMPTY) return "-"; 
        if (cell.kind == CellKind::TEXT) return cell.textValue.empty() ? "-" : cell.textValue; 
        if (cell.kind == CellKind::NUMBER || cell.kind == CellKind::FORMULA) { 
            double value = cell.numericValue; 
            double rounded = round(value * 1000000.0) / 1000000.0; 
            if (fabs(rounded - round(rounded)) < 1e-9) { 
                long long iv = llround(rounded); 
                return to_string(iv); 
            } else { 
                ostringstream oss; 
                oss.setf(ios::fixed); 
                oss << setprecision(6) << rounded; 
                string s = oss.str(); 
                while (s.size() > 1 && s.back() == '0') s.pop_back(); 
                if (!s.empty() && s.back() == '.') s.pop_back(); 
                return s; 
            } 
        } 
        return "-"; 
    } 
 
    static vector<string> split(const string &s, char delimiter) { 
        vector<string> parts; 
        string part; 
        for (char ch : s) { 
            if (ch == delimiter) { 
                parts.push_back(part); 
                part.clear(); 
            } else { 
                part.push_back(ch); 
            } 
        } 
        parts.push_back(part); 
        return parts; 
    } 
 
    bool isPureNumber(const string &s) const { 
        if (s.empty()) return false; 
        char *end = nullptr; 
        strtod(s.c_str(), &end); 
        return end == s.c_str() + s.size(); 
    } 
 
    void copyContent(const Cell &source, Cell &dest) { 
        Cell newCell; 
        newCell.kind = source.kind; 
        newCell.raw = source.raw; 
        newCell.numericValue = source.numericValue; 
        newCell.textValue = source.textValue; 
        dest = newCell; 
    } 
 
    bool isValidAddress(const CellAddress &addr) const { 
        return addr.valid() && addr.row >= 0 && addr.row < config.rows && addr.col >= 0 && addr.col < config.cols; 
    } 
 
    Cell &at(const CellAddress &addr) { 
        return cells[addr.row * config.cols + addr.col]; 
    } 
 
    const Cell &at(const CellAddress &addr) const { 
        return cells[addr.row * config.cols + addr.col]; 
    } 
 
    string addressToString(const CellAddress &addr) const { 
        string s; 
        s.push_back('A' + addr.col); 
        s += to_string(addr.row + 1); 
        return s; 
    } 
 
    void buildDependencies() { 
        for (int idx = 0; idx < (int)cells.size(); ++idx) { 
            Cell &cell = cells[idx]; 
            if (cell.kind != CellKind::FORMULA) continue; 
            vector<CellAddress> refs = extractReferences(cell.raw); 
            for (const CellAddress &ref : refs) { 
                if (!isValidAddress(ref)) { 
                    cell.error = CellError{true, "Bad Reference"}; 
                    cell.dependencies.clear(); 
                    break; 
                } 
                int depIdx = ref.row * config.cols + ref.col; 
                cell.dependencies.push_back(depIdx); 
            } 
        } 
        for (int idx = 0; idx < (int)cells.size(); ++idx) { 
            for (int dep : cells[idx].dependencies) { 
                if (dep >= 0 && dep < (int)cells.size()) { 
                    cells[dep].dependents.push_back(idx); 
                } 
            } 
        } 
    } 
 
    vector<CellAddress> extractReferences(const string &expr) const { 
        vector<CellAddress> refs; 
        for (size_t i = 0; i < expr.size();) { 
            if (isalpha(static_cast<unsigned char>(expr[i]))) { 
                size_t j = i; 
                string letters; 
                while (j < expr.size() && isalpha(static_cast<unsigned char>(expr[j]))) { 
                    letters.push_back(toupper(expr[j])); 
                    ++j; 
                } 
                if (letters == "PI" || letters == "EN") { 
                    i = j; 
                    continue; 
                } 
                string digits; 
                while (j < expr.size() && isdigit(static_cast<unsigned char>(expr[j]))) { 
                    digits.push_back(expr[j]); 
                    ++j; 
                } 
                if (!letters.empty() && !digits.empty()) { 
                    CellAddress addr; 
                    addr.col = letters[0] - 'A'; 
                    addr.row = stoi(digits) - 1; 
                    refs.push_back(addr); 
                } 
                i = j; 
            } else { 
                ++i; 
            } 
        } 
        return refs; 
    } 
 
    void detectCircularDependencies() { 
        int n = cells.size(); 
        vector<int> color(n, 0); 
        vector<int> stack; 
        function<void(int)> dfs = [&](int u) { 
            color[u] = 1; 
            stack.push_back(u); 
            for (int v : cells[u].dependencies) { 
                if (v < 0 || v >= n) continue; 
                if (color[v] == 0) { 
                    dfs(v); 
                } else if (color[v] == 1) { 
                    bool mark = false; 
                    for (int node : stack) { 
                        if (node == v) mark = true; 
                        if (mark) cells[node].error = CellError{true, "Circular Dependency"}; 
                    } 
                    cells[v].error = CellError{true, "Circular Dependency"}; 
                } 
            } 
            stack.pop_back(); 
            color[u] = 2; 
        }; 
        for (int i = 0; i < n; ++i) { 
            if (color[i] == 0) dfs(i); 
        } 
    } 
 
    void evaluateCells() { 
        int n = cells.size(); 
        vector<int> indegree(n, 0); 
        for (int i = 0; i < n; ++i) { 
            indegree[i] = cells[i].dependencies.size(); 
        } 
        CircularQueueInt q(n > 0 ? n : 1); 
        for (int i = 0; i < n; ++i) { 
            if (indegree[i] == 0) q.enqueue(i); 
        } 
        vector<bool> processed(n, false); 
        while (!q.empty()) { 
            int idx = q.dequeue(); 
            if (processed[idx]) continue; 
            processed[idx] = true; 
            evaluateCell(idx); 
            for (int dep : cells[idx].dependents) { 
                if (--indegree[dep] == 0) { 
                    q.enqueue(dep); 
                } 
            } 
        } 
        for (int i = 0; i < n; ++i) { 
            if (!processed[i]) { 
                evaluateCell(i); 
            } 
        } 
    } 
 
    void evaluateCell(int idx) { 
        Cell &cell = cells[idx]; 
        if (cell.error.hasError) return; 
        if (cell.kind == CellKind::EMPTY) return; 
        if (cell.kind == CellKind::TEXT) return; 
        if (cell.kind == CellKind::NUMBER) { 
            cell.numericValue = stod(cell.raw); 
            return; 
        } 
        if (cell.kind == CellKind::FORMULA) { 
            string message; 
            double value = 0.0; 
            auto resolver = [&](const string &addrText) -> FormulaEvaluator::ResolveResult { 
                FormulaEvaluator::ResolveResult res; 
                CellAddress addr = parseAddressToken(addrText); 
                if (!addr.valid() || !isValidAddress(addr)) { 
                    res.errorMessage = "Bad Reference"; 
                    return res; 
                } 
                const Cell &refCell = at(addr); 
                res.ok = true; 
                if (refCell.error.hasError) { 
                    res.hasError = true; 
                    res.errorMessage = "Propagated Error from " + addressToString(addr); 
                    return res; 
                } 
                if (refCell.kind == CellKind::EMPTY) { 
                    res.hasError = true; 
                    res.errorMessage = "Value Error: " + addressToString(addr) + " is empty"; 
                    return res; 
                } 
                if (refCell.kind == CellKind::TEXT) { 
                    res.hasError = true; 
                    res.errorMessage = "Value Error"; 
                    return res; 
                } 
                res.value = refCell.numericValue; 
                return res; 
            }; 
            bool ok = evaluator.evaluate(cell.raw, resolver, value, message); 
            if (!ok) { 
                cell.error = CellError{true, message}; 
            } else { 
                cell.numericValue = value; 
            } 
        } 
    } 
}; 
 
int main() { 
    ios::sync_with_stdio(false); 
    cin.tie(nullptr); 
 
    int cols, rows; 
    if (!(cin >> cols >> rows)) { 
        return 0; 
    } 
    Spreadsheet sheet(rows, cols); 
    string dummy; 
    getline(cin, dummy); 
    sheet.recompute(); 
    sheet.print(); 
    string line; 
    while (getline(cin, line)) { 
        string trimmed; 
        size_t start = line.find_first_not_of(" \t\n\r"); 
        if (start != string::npos) { 
            size_t end = line.find_last_not_of(" \t\n\r"); 
            trimmed = line.substr(start, end - start + 1); 
        } 
        if (trimmed.empty()) continue; 
        string upperTrim = trimmed; 
        for (char &ch : upperTrim) ch = toupper(ch); 
        if (upperTrim == "EXIT") { 
            break; 
        } else if (upperTrim.rfind("FILL", 0) == 0) { 
            sheet.handleFill(trimmed); 
        } else { 
            size_t eq = trimmed.find('='); 
            if (eq == string::npos) continue; 
            string cellPart = trimmed.substr(0, eq); 
            string contentPart = trimmed.substr(eq + 1); 
            CellAddress addr = parseAddressToken(cellPart); 
            if (!addr.valid() || !sheet.isInside(addr)) continue; 
            sheet.setCell(addr, contentPart); 
        } 
        sheet.recompute(); 
        sheet.print(); 
    } 
    return 0; 
}