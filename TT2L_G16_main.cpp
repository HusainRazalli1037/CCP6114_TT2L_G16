#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
using namespace std;

string trim(const string& text) {
    size_t start = text.find_first_not_of(" \t\r\n");
    if (start == string::npos) return "";   // string is all spaces
    size_t end = text.find_last_not_of(" \t\r\n");
    return text.substr(start, end - start + 1);
}

vector<string> splitStatements(const string& content) {
    vector<string> statements;
    string current = "";
    bool inQuotes = false;

    for (char ch : content) {
        if (ch == '"') {
            // TODO: flip inQuotes (true becomes false, false becomes true)
            inQuotes = !inQuotes;
        }

        if (ch == ';' && !inQuotes/* TODO: condition for "not inside quotes" */) {
            // TODO: trim current, add it to statements if it's not empty
            current = trim(current);
            if (current != ""){
                statements.push_back(current);
            }
            // TODO: clear current
            current = "";
        } else {
            // TODO: add ch to current
            current += ch;
        }
    }
    return statements;
}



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
        cout << ">" << stmt << ";" << endl;
    }

    return 0;
}


