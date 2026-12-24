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


