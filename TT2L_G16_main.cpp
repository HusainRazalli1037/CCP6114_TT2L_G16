#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cctype>
using namespace std;

//Function: file output
//Result: bila dibuka apa-apa function boleh tulis dalamnya
ofstream outFile;
string inputFileName = "fileInput.ms";

// ==================== SHARED DATA STRUCTURE ====================
// Shared Marksheet class agreed by the team (keep one copy when merging)
class Marksheet {
public:
    string name;
    vector<string> colNames;
    vector<string> colTypes;
    vector<vector<string>> rows;
};

Marksheet currentMarksheet;

//Function: print satu line dekat screen dan dekat output file
//Result: text diprint dekat screen dan output file
void printLine(const string& text) {
    cout << text << endl;
    if (outFile.is_open()) {
        outFile << text << endl;
    }
}
//Function: Buang spaces dan newlines dari kedua-dua pengakhiran string
//Result: return hasil yang ditrim
string trim(const string& text) {
    size_t start = text.find_first_not_of(" \t\r\n");
    if (start == string::npos) return "";
    size_t end = text.find_last_not_of(" \t\r\n");
    return text.substr(start, end - start + 1);
}

//Function: ambil semua input file sebagai satu string dan potongnya sebagai statement yang terpisah
//Result: return vector statement yang setiapnya telah ditrim tanpa ';' dihujungnya
vector<string> splitStatements(const string& content) {
    vector<string> statements;
    string current = "";
    bool inQuotes = false;

    for (char ch : content) {
        if (ch == '"') {
            inQuotes = !inQuotes;
        }

        if (ch == ';' && !inQuotes) {
            current = trim(current);
            if (current != ""){
                statements.push_back(current);
            }
            current = "";
        } else {
            current += ch;
        }
    }
    current = trim(current);
    if (current != "") {
        cout << "Error: missing ';' after: " << current << endl;
    }
    if (inQuotes) {
        cout << "Error: unclosed quotation mark in input file" << endl;
    }
    return statements;
}

//Function: Buka output file
//Result: output file dibuka, jika ada perkara yang salah error akan diprint dan file ditinggalkan tutup
void handleCreateFile(const string& stmt) {
    string fileName = trim(stmt.substr(11));

    if (fileName == "") {
        printLine("Error: no file name given");
        return;
    }
    if (outFile.is_open()) {
        outFile.close();
    }
    outFile.open(fileName);
    if (!outFile) {
        cout << "Error: cannot create " << fileName << endl;
        return;
    }
    outFile << "> " << stmt << ";" << endl;
}

//Function: print path input file
//Result: path diprint di screen dan di output file
void handleMarkbooks() {
    printLine("C:\\\\markbooks\\\\" + inputFileName);
}

// ==================== PERSON 3: INSERT ====================

// Function: toLowerStr
// Purpose : Converts all letters in a string to lowercase for consistent type comparison.
// Needs   : text - the input string to convert.
// Returns : A lowercase copy of text.
string toLowerStr(string text) {
    for (char& ch : text) {
        ch = static_cast<char>(tolower(static_cast<unsigned char>(ch)));
    }
    return text;
}

// Function: isValidInt
// Purpose : Checks whether a token is a valid plain integer (no quotes or decimals).
// Needs   : token - trimmed string token to check.
// Returns : true if token is a valid integer within int range, false otherwise.
bool isValidInt(const string& token) {
    if (token.empty()) {
        return false;
    }

    size_t start = 0;
    if (token[0] == '-' || token[0] == '+') {
        if (token.size() == 1) {
            return false;
        }
        start = 1;
    }

    for (size_t i = start; i < token.size(); i++) {
        if (!isdigit(static_cast<unsigned char>(token[i]))) {
            return false;
        }
    }

    try {
        int parsed = stoi(token);
        (void)parsed;
    } catch (...) {
        return false;
    }

    return true;
}

// Function: isValidQuotedString
// Purpose : Checks whether a token is enclosed in double quotes with no stray inner quotes.
// Needs   : token - trimmed string token to check.
// Returns : true if token starts and ends with '"', false otherwise.
bool isValidQuotedString(const string& token) {
    if (token.size() < 2 || token.front() != '"' || token.back() != '"') {
        return false;
    }

    for (size_t i = 1; i + 1 < token.size(); i++) {
        if (token[i] == '"') {
            return false;
        }
    }

    return true;
}

// Function: splitRowValues
// Purpose : Splits values inside [...] at commas while ignoring commas inside quotes.
// Needs   : listContent - raw text inside the square brackets.
//           tokens      - output vector that stores each trimmed value token.
//           errorMsg    - output string that receives the error reason if splitting fails.
// Returns : true if all values were split cleanly, false on syntax errors.
bool splitRowValues(const string& listContent, vector<string>& tokens, string& errorMsg) {
    tokens.clear();
    if (trim(listContent).empty()) {
        errorMsg = "Error: INSERT value list inside [] cannot be empty.";
        return false;
    }

    string current = "";
    bool inQuotes = false;

    for (size_t i = 0; i < listContent.size(); i++) {
        char ch = listContent[i];
        if (ch == '"') {
            inQuotes = !inQuotes;
            current += ch;
        } else if (ch == ',' && !inQuotes) {
            string cleaned = trim(current);
            if (cleaned.empty()) {
                errorMsg = "Error: Empty value detected between commas in INSERT.";
                return false;
            }
            tokens.push_back(cleaned);
            current = "";
        } else {
            current += ch;
        }
    }

    if (inQuotes) {
        errorMsg = "Error: Unclosed quotation mark in INSERT value list.";
        return false;
    }

    string lastToken = trim(current);
    if (lastToken.empty()) {
        errorMsg = "Error: Trailing comma with missing value in INSERT.";
        return false;
    }
    tokens.push_back(lastToken);

    return true;
}

// Function: handleInsert
// Purpose : Parses an INSERT statement, validates the marksheet name, LOC position,
//           column count, and data types (str/int), removes quotes from strings,
//           and adds the validated row into the marksheet.
// Needs   : stmt - the full INSERT statement (without trailing ';').
//           ms   - reference to the active Marksheet object.
// Returns : true if the row was inserted successfully, false if an error occurred.
bool handleInsert(const string& stmt, Marksheet& ms) {
    string cmd = trim(stmt);
    if (!cmd.empty() && cmd.back() == ';') {
        cmd.pop_back();
        cmd = trim(cmd);
    }

    // 1. Locate the [...] value list
    size_t openBracket = cmd.find('[');
    size_t closeBracket = cmd.rfind(']');
    if (openBracket == string::npos || closeBracket == string::npos || closeBracket <= openBracket) {
        printLine("Error: Missing or invalid [...] value list in INSERT.");
        return false;
    }

    if (!trim(cmd.substr(closeBracket + 1)).empty()) {
        printLine("Error: Unexpected text after ']' in INSERT.");
        return false;
    }

    // 2. Parse header: INSERT INTO <marksheet_name> LOC <row_number> SET
    string header = trim(cmd.substr(0, openBracket));
    istringstream iss(header);
    string kwInsert, kwInto, sheetName, kwLoc, locToken, kwSet, extra;

    if (!(iss >> kwInsert >> kwInto >> sheetName >> kwLoc >> locToken >> kwSet) || (iss >> extra)) {
        printLine("Error: Invalid INSERT syntax. Expected: INSERT INTO <name> LOC <num> SET [...];");
        return false;
    }

    if (kwInsert != "INSERT" || kwInto != "INTO" || kwLoc != "LOC" || kwSet != "SET") {
        printLine("Error: Invalid keywords in INSERT statement.");
        return false;
    }

    // 3. Check that the target marksheet exists and has columns
    if (ms.name.empty() || ms.name != sheetName) {
        printLine("Error: Marksheet '" + sheetName + "' does not exist.");
        return false;
    }

    if (ms.colNames.empty() || ms.colNames.size() != ms.colTypes.size()) {
        printLine("Error: Marksheet '" + sheetName + "' has no valid columns defined.");
        return false;
    }

    // 4. Validate LOC (1-based index; must be between 1 and current rows + 1)
    if (!isValidInt(locToken)) {
        printLine("Error: Invalid LOC value '" + locToken + "'. Must be a positive integer.");
        return false;
    }

    int loc = stoi(locToken);
    int maxAllowedLoc = static_cast<int>(ms.rows.size()) + 1;
    if (loc < 1 || loc > maxAllowedLoc) {
        printLine("Error: LOC " + to_string(loc) + " is out of range (valid: 1 to " + to_string(maxAllowedLoc) + ").");
        return false;
    }

    // 5. Split values inside [...] without breaking commas inside quotes
    string listContent = cmd.substr(openBracket + 1, closeBracket - openBracket - 1);
    vector<string> rawTokens;
    string errorMsg;
    if (!splitRowValues(listContent, rawTokens, errorMsg)) {
        printLine(errorMsg);
        return false;
    }

    // 6. Verify value count matches number of columns
    if (rawTokens.size() != ms.colNames.size()) {
        printLine("Error: Wrong number of values. Expected " + to_string(ms.colNames.size()) +
                  ", got " + to_string(rawTokens.size()) + ".");
        return false;
    }

    // 7. Validate each value against its column type and strip quotes from strings
    vector<string> cleanRow;
    cleanRow.reserve(rawTokens.size());

    for (size_t i = 0; i < rawTokens.size(); i++) {
        string colType = toLowerStr(ms.colTypes[i]);
        const string& token = rawTokens[i];

        if (colType == "str") {
            if (!isValidQuotedString(token)) {
                printLine("Error: Column '" + ms.colNames[i] + "' expects a quoted string (str), got: " + token);
                return false;
            }
            cleanRow.push_back(token.substr(1, token.size() - 2));
        } else if (colType == "int") {
            if (!isValidInt(token)) {
                printLine("Error: Column '" + ms.colNames[i] + "' expects an integer (int), got: " + token);
                return false;
            }
            cleanRow.push_back(token);
        } else {
            printLine("Error: Unsupported column type '" + ms.colTypes[i] + "'.");
            return false;
        }
    }

    // 8. Insert row into the marksheet at position (loc - 1)
    if (loc == maxAllowedLoc) {
        ms.rows.push_back(cleanRow);
    } else {
        ms.rows.insert(ms.rows.begin() + (loc - 1), cleanRow);
    }

    return true;
}

// ==================== END PERSON 3 ====================

//Function: Run kesuluruhan program. Baca input file, bahaginya kepada statement, memastikan identiti setiap satu dan pilih command yang tepat, seterusnya menutup file
//Result: input file dibaca dan proses seterusnya dapat dibuat
int main() {
    ifstream inFile("fileInput.ms");
    if (!inFile) {
        cout << "Error: cannot open fileInput.ms" << endl;
        return 1;
    }
    stringstream buffer;
    buffer << inFile.rdbuf();
    string content = buffer.str();

    vector<string> statements = splitStatements(content);
    for (const string& stmt : statements) {
        printLine("> " + stmt + ";");
        if (stmt.rfind("CREATE FILE", 0) == 0) {
            handleCreateFile(stmt);
        }
        else if (stmt.rfind("MARKBOOKS", 0) == 0) {
            handleMarkbooks();
        }
        else if (stmt.rfind("CREATE MARKSHEET", 0) == 0) {
            cout << "(CREATE MARKSHEET)" << endl;
        }
        else if (stmt.rfind("MARKSHEETS", 0) == 0) {
            cout << "(MARKSHEETS)" << endl;
        }
        else if (stmt.rfind("INSERT", 0) == 0) {
            handleInsert(stmt, currentMarksheet);
        }
        else if (stmt.rfind("PRINT", 0) == 0) {
            cout << "(PRINT)" << endl;
        }
        else {
            cout << "Error: unknown command" << endl;
        }
    }

    outFile.close();

    return 0;
}