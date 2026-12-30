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