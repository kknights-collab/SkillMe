#include <iostream>
#include <fstream>
#include <vector>
#include <map>
#include <set>
#include <string>
#include <sstream>
#include <iomanip>
#include <cctype>

using namespace std;

const string DB_FILE = "database.txt";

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

// Parse a single "key=value" token
bool parsePair(const string& token, string& key, string& val) {
    size_t eq = token.find('=');
    if (eq == string::npos) return false;
    key = trim(token.substr(0, eq));
    val = trim(token.substr(eq + 1));
    return !key.empty() && !val.empty();
}

// Check if a record matches all WHERE conditions (supports AND)
bool matches(const map<string, string>& row, const vector<pair<string, string>>& conditions) {
    for (const auto& cond : conditions) {
        auto it = row.find(cond.first);
        if (it == row.end() || it->second != cond.second) {
            return false;
        }
    }
    return true;
}

// Print rows as an aligned table (with a line after each record)
void showTable(const vector<map<string, string>>& table) {
    if (table.empty()) {
        cout << "Table is empty.\n";
        return;
    }

    // Collect all unique column names across every record
    set<string> cols;
    for (const auto& row : table) {
        for (const auto& p : row) {
            cols.insert(p.first);
        }
    }

    // Find max width needed for each column
    map<string, int> width;
    for (const auto& col : cols) {
        width[col] = col.size();
    }
    for (const auto& row : table) {
        for (const auto& col : cols) {
            auto it = row.find(col);
            if (it != row.end() && (int)it->second.size() > width[col]) {
                width[col] = it->second.size();
            }
        }
    }

    // Helper to print horizontal border
    auto printBorder = [&]() {
        cout << "+";
        for (const auto& col : cols) {
            cout << string(width[col] + 2, '-') << "+";
        }
        cout << "\n";
    };

    // Print header
    printBorder();
    cout << "|";
    for (const auto& col : cols) {
        cout << " " << left << setw(width[col]) << col << " |";
    }
    cout << "\n";
    printBorder();

    // Print each row followed by a separator line
    for (const auto& row : table) {
        cout << "|";
        for (const auto& col : cols) {
            auto it = row.find(col);
            string val = (it != row.end()) ? it->second : "";
            cout << " " << left << setw(width[col]) << val << " |";
        }
        cout << "\n";
        printBorder();
    }

    cout << table.size() << " row(s) found.\n";
}

// Save all records to a file (format: key1=val1;key2=val2)
void saveTable(const string& path, const vector<map<string, string>>& table) {
    ofstream file(path);
    if (!file.is_open()) {
        cout << "Error: Could not open '" << path << "' for saving.\n";
        return;
    }

    for (const auto& row : table) {
        bool first = true;
        for (const auto& p : row) {
            if (!first) file << ";";
            file << p.first << "=" << p.second;
            first = false;
        }
        file << "\n";
    }
    file.close();
    cout << "Saved " << table.size() << " record(s) to " << path << ".\n";
}

// Load records from file into table
void loadTable(const string& path, vector<map<string, string>>& table) {
    ifstream file(path);
    if (!file.is_open()) {
        cout << "No existing database file found. Starting fresh.\n";
        return;
    }

    table.clear();
    string line;
    while (getline(file, line)) {
        line = trim(line);
        if (line.empty()) continue;

        map<string, string> row;
        stringstream ss(line);
        string field;
        while (getline(ss, field, ';')) {
            string key, val;
            if (parsePair(field, key, val)) {
                row[key] = val;
            }
        }
        if (!row.empty()) {
            table.push_back(row);
        }
    }
    file.close();
    cout << "Loaded " << table.size() << " record(s) from " << path << ".\n";
}

// Parse WHERE conditions starting at index 'start' up to end or "SET"
bool parseConditions(const vector<string>& parts, int& idx,
                     vector<pair<string, string>>& conditions, bool stopAtSet = false) {
    conditions.clear();
    while (idx < (int)parts.size()) {
        if (stopAtSet && toUpper(parts[idx]) == "SET") {
            break;
        }

        string key, val;
        if (!parsePair(parts[idx], key, val)) {
            cout << "Error: Invalid condition '" << parts[idx] << "'. Expected field=value.\n";
            return false;
        }
        conditions.push_back({key, val});
        idx++;

        // Support optional AND for stretch goal
        if (idx < (int)parts.size() && toUpper(parts[idx]) == "AND") {
            idx++;
            if (idx >= (int)parts.size() || (stopAtSet && toUpper(parts[idx]) == "SET")) {
                cout << "Error: Expected another condition after AND.\n";
                return false;
            }
        } else {
            break;
        }
    }
    return !conditions.empty();
}

int main() {
    vector<map<string, string>> table;
    loadTable(DB_FILE, table);

    cout << "\nDataVault: Mini In-Memory Database (Week 2)\n";
    cout << "Type HELP to see all available commands.\n\n";

    string line;
    while (true) {
        cout << "db> ";
        if (!getline(cin, line)) break;

        line = trim(line);
        if (line.empty()) continue;

        vector<string> parts = split(line);
        string cmd = toUpper(parts[0]);

        if (cmd == "QUIT") {
            saveTable(DB_FILE, table);
            cout << "Bye!\n";
            break;
        }
        else if (cmd == "HELP") {
            cout << "Available commands:\n";
            cout << "  INSERT key=value ...                            - Add a record\n";
            cout << "  SELECT ALL                                      - Display all records\n";
            cout << "  SELECT WHERE field=value [AND field2=value2]    - Filter and display records\n";
            cout << "  UPDATE WHERE field=value SET field2=value2      - Update matching records\n";
            cout << "  DELETE WHERE field=value [AND field2=value2]    - Delete matching records\n";
            cout << "  HELP                                            - List all commands\n";
            cout << "  QUIT                                            - Save and exit\n";
        }
        else if (cmd == "INSERT") {
            if (parts.size() < 2) {
                cout << "Error: Nothing to insert. Example: INSERT name=Asha age=21\n";
                continue;
            }

            map<string, string> row;
            bool valid = true;
            for (int i = 1; i < (int)parts.size(); i++) {
                string key, val;
                if (!parsePair(parts[i], key, val)) {
                    cout << "Error: Invalid pair '" << parts[i] << "'. Expected key=value.\n";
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
            }
            else if (parts.size() >= 3 && toUpper(parts[1]) == "WHERE") {
                int idx = 2;
                vector<pair<string, string>> conditions;
                if (parseConditions(parts, idx, conditions) && idx == (int)parts.size()) {
                    vector<map<string, string>> filtered;
                    for (const auto& row : table) {
                        if (matches(row, conditions)) {
                            filtered.push_back(row);
                        }
                    }
                    showTable(filtered);
                } else {
                    cout << "Usage: SELECT WHERE field=value [AND field2=value2]\n";
                }
            }
            else {
                cout << "Error: Try 'SELECT ALL' or 'SELECT WHERE field=value'\n";
            }
        }
        else if (cmd == "UPDATE") {
            if (parts.size() >= 5 && toUpper(parts[1]) == "WHERE") {
                int idx = 2;
                vector<pair<string, string>> conditions;
                if (!parseConditions(parts, idx, conditions, true)) {
                    continue;
                }

                if (idx >= (int)parts.size() || toUpper(parts[idx]) != "SET" || idx + 1 >= (int)parts.size()) {
                    cout << "Error: Missing SET clause. Usage: UPDATE WHERE field=value SET field2=value2\n";
                    continue;
                }

                idx++; // skip "SET"
                string setKey, setVal;
                if (!parsePair(parts[idx], setKey, setVal)) {
                    cout << "Error: Invalid SET pair '" << parts[idx] << "'. Expected field=value.\n";
                    continue;
                }

                int updated = 0;
                for (auto& row : table) {
                    if (matches(row, conditions)) {
                        row[setKey] = setVal;
                        updated++;
                    }
                }
                cout << "Updated " << updated << " row(s).\n";
            }
            else {
                cout << "Usage: UPDATE WHERE field=value SET field2=value2\n";
            }
        }
        else if (cmd == "DELETE") {
            if (parts.size() >= 3 && toUpper(parts[1]) == "WHERE") {
                int idx = 2;
                vector<pair<string, string>> conditions;
                if (parseConditions(parts, idx, conditions) && idx == (int)parts.size()) {
                    vector<map<string, string>> kept;
                    int deleted = 0;
                    for (const auto& row : table) {
                        if (matches(row, conditions)) {
                            deleted++;
                        } else {
                            kept.push_back(row);
                        }
                    }
                    table = kept;
                    cout << "Deleted " << deleted << " row(s).\n";
                } else {
                    cout << "Usage: DELETE WHERE field=value [AND field2=value2]\n";
                }
            }
            else {
                cout << "Usage: DELETE WHERE field=value [AND field2=value2]\n";
            }
        }
        else {
            cout << "Error: Unknown command '" << parts[0] << "'. Type HELP for commands.\n";
        }
    }

    return 0;
}
