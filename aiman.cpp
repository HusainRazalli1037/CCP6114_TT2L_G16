// Sends screen output to the terminal and file output to outFile
void output(string screenText, string fileText) {
    cout << screenText;

    if (outFile.is_open()) {
        outFile << fileText;
    }
}

// Finds a marksheet by name and prints it in CSV format
void printMarksheet(string statement) {
    // Extract the marksheet name from the command (e.g., "PRINT Math101")
    string command, marksheetName;
    stringstream ss(statement);
    ss >> command >> marksheetName;

    // Remove trailing semicolon if still attached
    if (!marksheetName.empty() && marksheetName.back() == ';') {
        marksheetName.pop_back();
    }

    // Search for the marksheet in the shared vector
    int index = -1;
    for (int i = 0; i < marksheets.size(); i++) {
        if (marksheets[i].name == marksheetName) {
            index = i;
            break;
        }
    }

    // Stop if the marksheet was not found
    if (index == -1) {
        cout << "Error: Marksheet does not exist." << endl;
        return;
    }

    // Stop if the output file is not open
    if (!outFile.is_open()) {
        cout << "Error: Output file is not open." << endl;
        return;
    }

    Marksheet &ms = marksheets[index];
    string screenText = "";
    string fileText = "";

    // 1. Build the top column letter row (-,A,B,C...) for the screen only
    screenText += "-";
    for (int i = 0; i < ms.columns.size(); i++) {
        char letter = 'A' + i;
        screenText += ",";
        screenText += letter;
    }
    screenText += "\n";

    // 2. Build the column headers row (screen gets row number "0,", file does not)
    screenText += "0,";
    for (int i = 0; i < ms.columns.size(); i++) {
        screenText += ms.columns[i].name;
        fileText += ms.columns[i].name;

        if (i < ms.columns.size() - 1) {
            screenText += ",";
            fileText += ",";
        }
    }
    screenText += "\n";
    fileText += "\n";

    // 3. Build each student record row (screen gets row numbers 1, 2, 3...)
    for (int i = 0; i < ms.rows.size(); i++) {
        screenText += to_string(i + 1) + ",";

        for (int j = 0; j < ms.rows[i].size(); j++) {
            screenText += ms.rows[i][j];
            fileText += ms.rows[i][j];

            if (j < ms.rows[i].size() - 1) {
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
