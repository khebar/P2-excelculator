#include <iostream>
#include <string>
#include <sstream>
#include <algorithm>
#include <cctype>
#include "Spreadsheet.h"

using namespace std;

// Trim whitespace from both ends of a string
string trim(const string& str) {
    size_t start = 0;
    while (start < str.length() && isspace(str[start])) {
        start++;
    }

    size_t end = str.length();
    while (end > start && isspace(str[end - 1])) {
        end--;
    }

    return str.substr(start, end - start);
}

// Parse a Set command: A1 = 5 or A1=B1+2
bool parseSetCommand(const string& line, string& address, string& content) {
    size_t eqPos = line.find('=');

    if (eqPos == string::npos) {
        return false;
    }

    address = trim(line.substr(0, eqPos));
    content = trim(line.substr(eqPos + 1));

    return !address.empty();
}

// Parse a Fill command: Fill(A1, B1:C3)
bool parseFillCommand(const string& line, string& source,
                     string& rangeStart, string& rangeEnd) {
    // Remove "Fill(" and ")"
    string upper = line;
    transform(upper.begin(), upper.end(), upper.begin(), ::toupper);

    if (upper.find("FILL") != 0 && upper.find("FIL") != 0) {
        return false;
    }

    size_t openParen = line.find('(');
    size_t closeParen = line.rfind(')');

    if (openParen == string::npos || closeParen == string::npos) {
        return false;
    }

    string args = line.substr(openParen + 1, closeParen - openParen - 1);

    // Parse arguments: source, range
    size_t comma = args.find(',');
    if (comma == string::npos) {
        return false;
    }

    source = trim(args.substr(0, comma));

    string range = trim(args.substr(comma + 1));

    // Parse range: B1:C3
    size_t colon = range.find(':');
    if (colon == string::npos) {
        return false;
    }

    rangeStart = trim(range.substr(0, colon));
    rangeEnd = trim(range.substr(colon + 1));

    return !source.empty() && !rangeStart.empty() && !rangeEnd.empty();
}

int main() {
    int rows, cols;

    // Read grid dimensions
    cin >> rows >> cols;
    cin.ignore(); // Ignore newline

    if (rows <= 0 || rows > 26 || cols <= 0 || cols > 26) {
        cout << "Invalid dimensions. R and C must be between 1 and 26." << endl;
        return 1;
    }

    Spreadsheet sheet(rows, cols);

    // Display initial empty grid
    sheet.display();

    // Main interactive loop
    string line;
    while (true) {
        getline(cin, line);
        line = trim(line);

        if (line.empty()) {
            continue;
        }

        // Check for exit command
        string upperLine = line;
        transform(upperLine.begin(), upperLine.end(), upperLine.begin(), ::toupper);

        if (upperLine == "EXIT" || upperLine == "QUIT") {
            break;
        }

        // Check for undo command
        if (upperLine == "CTRL+Z" || upperLine == "UNDO") {
            if (sheet.undo()) {
                sheet.display();
                sheet.displayErrors();
            } else {
                cout << "Nothing to undo" << endl;
            }
            continue;
        }

        // Check for Fill command
        string source, rangeStart, rangeEnd;
        if (parseFillCommand(line, source, rangeStart, rangeEnd)) {
            sheet.autoFill(source, rangeStart, rangeEnd);
            sheet.display();
            sheet.displayErrors();
            continue;
        }

        // Check for Set command (A1 = value)
        string address, content;
        if (parseSetCommand(line, address, content)) {
            sheet.setCell(address, content);
            sheet.display();
            sheet.displayErrors();
            continue;
        }

        // Unknown command
        cout << "Unknown command: " << line << endl;
    }

    return 0;
}
