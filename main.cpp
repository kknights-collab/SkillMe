#include <iostream>
#include <vector>
#include <map>
#include <set>
#include <string>
#include <sstream>
#include <iomanip>
#include <cctype>

using namespace std;

// Remove extra spaces from start and end
string trim(string s) {
    while (!s.empty() && isspace(s.front())) s.erase(s.begin());
    while (!s.empty() && isspace(s.back())) s.pop_back();
    return s;
}

// Convert command to uppercase so insert / INSERT both work
string toUpper(string s) {
    for (char& c : s) {
        c = toupper(c);
    }
    return s;
}

// Split a line into words by spaces
vector<string> split(string line) {
    vector<string> words;
    stringstream ss(line);
    string word;
    while (ss >> word) {
        words.push_back(word);
    }
    return words;
}

// Print all rows as an aligned table (with a line after each record)
void showTable(vector<map<string, string>>& table) {
    if (table.empty()) {
        cout << "Table is empty.\n";
        return;
    }

    // Collect all unique column names across every record
    set<string> cols;
    for (auto& row : table) {
        for (auto& p : row) {
            cols.insert(p.first);
        }
    }

    // Find max width needed for each column
    map<string, int> width;
    for (auto& col : cols) {
        width[col] = col.size();
    }
    for (auto& row : table) {
        for (auto& col : cols) {
            if (row.count(col) && (int)row[col].size() > width[col]) {
                width[col] = row[col].size();
            }
        }
    }

    // Print top border
    cout << "+";
    for (auto& col : cols) {
        cout << string(width[col] + 2, '-') << "+";
    }
    cout << "\n";

    // Print header
    cout << "|";
    for (auto& col : cols) {
        cout << " " << left << setw(width[col]) << col << " |";
    }
    cout << "\n";

    // Print header separator
    cout << "+";
    for (auto& col : cols) {
        cout << string(width[col] + 2, '-') << "+";
    }
    cout << "\n";

    // Print each row followed by a separator line
    for (auto& row : table) {
        cout << "|";
        for (auto& col : cols) {
            string val = row.count(col) ? row[col] : "";
            cout << " " << left << setw(width[col]) << val << " |";
        }
        cout << "\n";

        cout << "+";
        for (auto& col : cols) {
            cout << string(width[col] + 2, '-') << "+";
        }
        cout << "\n";
    }

    cout << table.size() << " row(s) found.\n";
}

int main() {
    vector<map<string, string>> table;
    string line;

    cout << "Mini In-Memory Database\n";
    cout << "Commands: INSERT key=value ... | SELECT ALL | HELP | QUIT\n\n";

    while (true) {
        cout << "db> ";
        if (!getline(cin, line)) break;

        line = trim(line);
        if (line.empty()) continue;

        vector<string> parts = split(line);
        string cmd = toUpper(parts[0]);

        if (cmd == "QUIT") {
            cout << "Bye!\n";
            break;
        }
        else if (cmd == "HELP") {
            cout << "Available commands:\n";
            cout << "  INSERT key=value ...  - Add a record with any number of fields\n";
            cout << "  SELECT ALL            - Display all records in an aligned table\n";
            cout << "  HELP                  - List all implemented commands\n";
            cout << "  QUIT                  - Exit the program\n";
        }
        else if (cmd == "INSERT") {
            if (parts.size() < 2) {
                cout << "Error: Nothing to insert. Example: INSERT name=Asha age=21\n";
                continue;
            }

            map<string, string> row;
            bool valid = true;

            // Loop handles an arbitrary number of key=value pairs
            for (int i = 1; i < (int)parts.size(); i++) {
                size_t eq = parts[i].find('=');
                if (eq == string::npos) {
                    cout << "Error: Missing '=' in '" << parts[i] << "'.\n";
                    valid = false;
                    break;
                }

                string key = trim(parts[i].substr(0, eq));
                string val = trim(parts[i].substr(eq + 1));

                if (key.empty() || val.empty()) {
                    cout << "Error: Key or value cannot be empty in '" << parts[i] << "'.\n";
                    valid = false;
                    break;
                }

                row[key] = val;
            }

            if (valid) {
                table.push_back(row);
                cout << "Inserted!\n";
            }
        }
        else if (cmd == "SELECT") {
            if (parts.size() == 2 && toUpper(parts[1]) == "ALL") {
                showTable(table);
            } else {
                cout << "Error: Try 'SELECT ALL'\n";
            }
        }
        else {
            cout << "Error: Unknown command '" << parts[0] << "'. Type HELP for commands.\n";
        }
    }

    return 0;
}
