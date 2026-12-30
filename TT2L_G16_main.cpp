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

// ==================== PERSON 2: MARKSHEET ====================

// Struktur satu lajur dalam marksheet
struct Column {
    string name;
    string type; // "str" atau "int"
};

// Struktur satu marksheet (nama + senarai lajur + baris data untuk kegunaan modul lain)
struct Marksheet {
    string name;
    vector<Column> columns;
    vector<vector<string>> rows;
};

// Senarai marksheet yang dikongsi dalam program
vector<Marksheet> marksheets;

// Helper: buang tanda "..." di awal & akhir jika ada
string stripQuotes(const string& text) {
    string s = trim(text);
    if (s.size() >= 2 && s.front() == '"' && s.back() == '"') {
        return s.substr(1, s.size() - 2);
    }
    return s;
}

// Helper: semak sama ada nama marksheet sudah wujud
bool marksheetExists(const string& name) {
    for (const auto& ms : marksheets) {
        if (ms.name == name) {
            return true;
        }
    }
    return false;
}

// Function: Parse dan cipta marksheet baharu
// Format: CREATE MARKSHEET <name>({"col":"str","col2":"int",});
void handleCreateMarksheet(const string& stmt) {
    // Buang awalan "CREATE MARKSHEET"
    string rest = trim(stmt.substr(16));

    size_t openParen = rest.find('(');
    size_t closeParen = rest.rfind(')');
    if (openParen == string::npos || closeParen == string::npos || closeParen <= openParen) {
        printLine("Error: broken syntax in CREATE MARKSHEET (missing parentheses)");
        return;
    }

    string name = trim(rest.substr(0, openParen));
    if (name.empty()) {
        printLine("Error: missing marksheet name");
        return;
    }
    if (marksheetExists(name)) {
        printLine("Error: marksheet '" + name + "' already exists");
        return;
    }

    string insideParen = trim(rest.substr(openParen + 1, closeParen - openParen - 1));
    if (insideParen.size() < 2 || insideParen.front() != '{' || insideParen.back() != '}') {
        printLine("Error: broken syntax in CREATE MARKSHEET (expected {...})");
        return;
    }

    string body = trim(insideParen.substr(1, insideParen.size() - 2));
    if (body.empty()) {
        printLine("Error: marksheet must have at least one column");
        return;
    }

    // Pecahkan pasangan "col":"type" mengikut koma (ambil kira quotes)
    vector<string> tokens;
    string current = "";
    bool inQuotes = false;
    for (char ch : body) {
        if (ch == '"') inQuotes = !inQuotes;
        if (ch == ',' && !inQuotes) {
            tokens.push_back(trim(current));
            current.clear();
        } else {
            current += ch;
        }
    }
    if (inQuotes) {
        printLine("Error: unclosed quote in CREATE MARKSHEET");
        return;
    }
    // Terima trailing comma (contoh: ...,"student_assignment":"int",})
    string lastToken = trim(current);
    if (!lastToken.empty()) {
        tokens.push_back(lastToken);
    }

    vector<Column> cols;
    for (const string& tok : tokens) {
        if (tok.empty()) continue;

        // Cari ':' di luar quotes
        bool tokQuotes = false;
        size_t colonPos = string::npos;
        for (size_t i = 0; i < tok.size(); ++i) {
            if (tok[i] == '"') tokQuotes = !tokQuotes;
            if (tok[i] == ':' && !tokQuotes) {
                colonPos = i;
                break;
            }
        }

        if (colonPos == string::npos) {
            printLine("Error: broken syntax in column definition: " + tok);
            return;
        }

        string rawName = trim(tok.substr(0, colonPos));
        string rawType = trim(tok.substr(colonPos + 1));

        if (rawName.size() < 2 || rawName.front() != '"' || rawName.back() != '"') {
            printLine("Error: column name must be quoted: " + rawName);
            return;
        }

        string colName = stripQuotes(rawName);
        string colType = stripQuotes(rawType); // sokong "str"/"int" atau str/int

        if (colName.empty()) {
            printLine("Error: empty column name");
            return;
        }
        if (colType != "str" && colType != "int") {
            printLine("Error: invalid column type '" + colType + "' for '" + colName + "' (must be str or int)");
            return;
        }

        cols.push_back({colName, colType});

        if (cols.size() > 10) {
            printLine("Error: maximum of 10 columns exceeded");
            return;
        }
    }

    if (cols.empty()) {
        printLine("Error: no valid columns found in CREATE MARKSHEET");
        return;
    }

    Marksheet ms;
    ms.name = name;
    ms.columns = cols;
    marksheets.push_back(ms);
}

// Function: Papar semua nama marksheet
void handleMarksheets() {
    for (const auto& ms : marksheets) {
        printLine(ms.name);
    }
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
// Purpose : Parses an INSERT statement, finds the marksheet by name, validates the LOC
//           position, column count and data types (str/int), removes quotes from strings,
//           and adds the validated row into the marksheet.
// Needs   : stmt - the full INSERT statement (without trailing ';').
// Returns : true if the row was inserted successfully, false if an error occurred.
bool handleInsert(const string& stmt) {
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

    // 3. Find the target marksheet in the shared list
    Marksheet* ms = nullptr;
    for (auto& sheet : marksheets) {
        if (sheet.name == sheetName) {
            ms = &sheet;
            break;
        }
    }
    if (ms == nullptr) {
        printLine("Error: Marksheet '" + sheetName + "' does not exist.");
        return false;
    }

    if (ms->columns.empty()) {
        printLine("Error: Marksheet '" + sheetName + "' has no valid columns defined.");
        return false;
    }

    // 4. Validate LOC (1-based index; must be between 1 and current rows + 1)
    if (!isValidInt(locToken)) {
        printLine("Error: Invalid LOC value '" + locToken + "'. Must be a positive integer.");
        return false;
    }

    int loc = stoi(locToken);
    int maxAllowedLoc = static_cast<int>(ms->rows.size()) + 1;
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
    if (rawTokens.size() != ms->columns.size()) {
        printLine("Error: Wrong number of values. Expected " + to_string(ms->columns.size()) +
                  ", got " + to_string(rawTokens.size()) + ".");
        return false;
    }

    // 7. Validate each value against its column type and strip quotes from strings
    vector<string> cleanRow;
    cleanRow.reserve(rawTokens.size());

    for (size_t i = 0; i < rawTokens.size(); i++) {
        string colType = toLowerStr(ms->columns[i].type);
        const string& token = rawTokens[i];

        if (colType == "str") {
            if (!isValidQuotedString(token)) {
                printLine("Error: Column '" + ms->columns[i].name + "' expects a quoted string (str), got: " + token);
                return false;
            }
            cleanRow.push_back(token.substr(1, token.size() - 2));
        } else if (colType == "int") {
            if (!isValidInt(token)) {
                printLine("Error: Column '" + ms->columns[i].name + "' expects an integer (int), got: " + token);
                return false;
            }
            cleanRow.push_back(token);
        } else {
            printLine("Error: Unsupported column type '" + ms->columns[i].type + "'.");
            return false;
        }
    }

    // 8. Insert row into the marksheet at position (loc - 1)
    if (loc == maxAllowedLoc) {
        ms->rows.push_back(cleanRow);
    } else {
        ms->rows.insert(ms->rows.begin() + (loc - 1), cleanRow);
    }

    return true;
}

// ==================== END PERSON 3 ====================
//Function: Run kesuluruhan program. Baca input file, bahaginya kepada statement, memastikan identiti setiap satu dan pilih command yang tepat, seterusnya menutup file
//Result: input file dibaca dan proses seterusnya dapat dibuat

// ==================== PERSON 4: PRINT ====================

// Sends screen output to the terminal and file output to outFile
void output(const string& screenText, const string& fileText) {
    cout << screenText;

    if (outFile.is_open()) {
        outFile << fileText;
    }
}

// Finds a marksheet by name and prints it in CSV format
void printMarksheet(const string& statement) {
    // Extract the marksheet name from the command (e.g., "PRINT Math101")
    string command, marksheetName;
    stringstream ss(statement);
    ss >> command >> marksheetName;

    // Remove trailing semicolon if still attached
    if (!marksheetName.empty() && marksheetName.back() == ';') {
        marksheetName.pop_back();
    }

    // Search for the marksheet in the shared vector
    Marksheet* found = nullptr;
    for (auto& sheet : marksheets) {
        if (sheet.name == marksheetName) {
            found = &sheet;
            break;
        }
    }

    // Stop if the marksheet was not found
    if (found == nullptr) {
        printLine("Error: Marksheet '" + marksheetName + "' does not exist.");
        return;
    }

    Marksheet& ms = *found;
    string screenText = "";
    string fileText = "";

    // 1. Build the top column letter row (-,A,B,C...) for the screen only
    screenText += "-";
    for (size_t i = 0; i < ms.columns.size(); i++) {
        char letter = static_cast<char>('A' + i);
        screenText += ",";
        screenText += letter;
    }
    screenText += "\n";

    // 2. Build the column headers row (screen gets row number "0,", file does not)
    screenText += "0,";
    for (size_t i = 0; i < ms.columns.size(); i++) {
        screenText += ms.columns[i].name;
        fileText += ms.columns[i].name;

        if (i + 1 < ms.columns.size()) {
            screenText += ",";
            fileText += ",";
        }
    }
    screenText += "\n";
    fileText += "\n";

    // 3. Build each student record row (screen gets row numbers 1, 2, 3...)
    for (size_t i = 0; i < ms.rows.size(); i++) {
        screenText += to_string(i + 1) + ",";

        for (size_t j = 0; j < ms.rows[i].size(); j++) {
            screenText += ms.rows[i][j];
            fileText += ms.rows[i][j];

            if (j + 1 < ms.rows[i].size()) {
                screenText += ",";
                fileText += ",";
            }
        }
        screenText += "\n";
        fileText += "\n";
    }

    // Print to terminal and write to file
    output(screenText, fileText);
}

// ==================== END PERSON 4 ====================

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
            handleCreateMarksheet(stmt);
        }
        else if (stmt.rfind("MARKSHEETS", 0) == 0) {
            handleMarksheets();
        }
       else if (stmt.rfind("INSERT", 0) == 0) {
            handleInsert(stmt);
        }
       else if (stmt.rfind("PRINT", 0) == 0) {
            printMarksheet(stmt);
        }
        else {
            cout << "Error: unknown command" << endl;
        }
    }

    outFile.close();

    return 0;
}
