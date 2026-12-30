#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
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
            handleCreateMarksheet(stmt);
        }
        else if (stmt.rfind("MARKSHEETS", 0) == 0) {
            handleMarksheets();
        }
        else if (stmt.rfind("INSERT", 0) == 0) {
            cout << "(INSERT)" << endl;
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


