#include <iostream>
#include <fstream>
#include <vector>
#include <map>
#include <unordered_map>
#include <set>
#include <string>
#include <sstream>
#include <iomanip>
#include <cctype>
#include <algorithm>
#include <chrono>
#include <utility>
#include <stdexcept>

using namespace std;

const string DB_FILE = "database.txt";

// Multiple indexes: fieldName -> (fieldValue -> list of row indices)
using IndexMap = map<string, unordered_map<string, vector<size_t>>>;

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

// Check if a string is a valid number (for smart numeric sorting)
bool isNumber(const string& s, double& num) {
    if (s.empty()) return false;
    try {
        size_t pos = 0;
        num = stod(s, &pos);
        return pos == s.size();
    } catch (...) {
        return false;
    }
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

// Rebuild a single index from scratch
void buildIndex(const string& field, const vector<map<string, string>>& table, IndexMap& indexes) {
    unordered_map<string, vector<size_t>> idx;
    for (size_t i = 0; i < table.size(); i++) {
        auto it = table[i].find(field);
        if (it != table[i].end()) {
            idx[it->second].push_back(i);
        }
    }
    indexes[field] = move(idx);
}

// Rebuild all active indexes (used after UPDATE, DELETE, or loadTable)
void rebuildAllIndexes(const vector<map<string, string>>& table, IndexMap& indexes) {
    for (auto& p : indexes) {
        buildIndex(p.first, table, indexes);
    }
}

// Print rows as an aligned table (with a line after each record)
void showTable(const vector<map<string, string>>& table) {
    if (table.empty()) {
        cout << "Table is empty.\n";
        return;
    }

    set<string> cols;
    for (const auto& row : table) {
        for (const auto& p : row) {
            cols.insert(p.first);
        }
    }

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

    auto printBorder = [&]() {
        cout << "+";
        for (const auto& col : cols) {
            cout << string(width[col] + 2, '-') << "+";
        }
        cout << "\n";
    };

    printBorder();
    cout << "|";
    for (const auto& col : cols) {
        cout << " " << left << setw(width[col]) << col << " |";
    }
    cout << "\n";
    printBorder();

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

// Parse WHERE conditions up to end, SET, ORDER, or LIMIT
bool parseConditions(const vector<string>& parts, int& idx,
                     vector<pair<string, string>>& conditions) {
    conditions.clear();
    while (idx < (int)parts.size()) {
        string up = toUpper(parts[idx]);
        if (up == "SET" || up == "ORDER" || up == "LIMIT") {
            break;
        }

        string key, val;
        if (!parsePair(parts[idx], key, val)) {
            cout << "Error: Invalid condition '" << parts[idx] << "'. Expected field=value.\n";
            return false;
        }
        conditions.push_back({key, val});
        idx++;

        if (idx < (int)parts.size() && toUpper(parts[idx]) == "AND") {
            idx++;
            if (idx >= (int)parts.size()) {
                cout << "Error: Expected another condition after AND.\n";
                return false;
            }
        } else {
            break;
        }
    }
    return !conditions.empty();
}

// Run performance benchmark: Linear Scan vs Hash Index
void runBenchmark(int n) {
    if (n <= 0) {
        cout << "Error: N must be a positive integer.\n";
        return;
    }

    cout << "\nGenerating " << n << " synthetic records...\n";
    vector<map<string, string>> benchTable;
    benchTable.reserve(n);
    unordered_map<string, vector<size_t>> benchIndex;

    for (int i = 0; i < n; i++) {
        map<string, string> row;
        string idStr = to_string(i);
        row["id"] = idStr;
        row["name"] = "User_" + idStr;
        row["age"] = to_string(18 + (i % 50));
        benchTable.push_back(row);
        benchIndex[idStr].push_back(i);
    }

    const int QUERIES = 1000;
    vector<string> targets;
    targets.reserve(QUERIES);
    for (int i = 0; i < QUERIES; i++) {
        int step = max(1, n / QUERIES);
        int targetId = (i * step) % n;
        targets.push_back(to_string(targetId));
    }

    // 1. Linear scan benchmark (O(N) per query)
    auto startLinear = chrono::steady_clock::now();
    size_t linearMatches = 0;
    for (const string& target : targets) {
        for (const auto& row : benchTable) {
            auto it = row.find("id");
            if (it != row.end() && it->second == target) {
                linearMatches++;
            }
        }
    }
    auto endLinear = chrono::steady_clock::now();
    double linearMs = chrono::duration<double, milli>(endLinear - startLinear).count();

    // 2. Hash index benchmark (repeated so the total time is easy to measure)
    const int INDEX_ROUNDS = 1000;
    volatile size_t sink = 0; // prevents compiler from skipping repeated lookups
    size_t indexMatches = 0;

    auto startIndex = chrono::steady_clock::now();
    for (int r = 0; r < INDEX_ROUNDS; r++) {
        size_t roundMatches = 0;
        for (const string& target : targets) {
            auto it = benchIndex.find(target);
            if (it != benchIndex.end()) {
                roundMatches += it->second.size();
            }
            sink = roundMatches;
        }
        indexMatches = roundMatches;
    }
    auto endIndex = chrono::steady_clock::now();
    (void)sink;

    double totalIndexMs = chrono::duration<double, milli>(endIndex - startIndex).count();
    double indexMs = totalIndexMs / INDEX_ROUNDS;
    double indexUs = indexMs * 1000.0;

    cout << "\n================ BENCHMARK RESULTS ================\n";
    cout << "Records      : " << n << "\n";
    cout << "Lookups      : " << QUERIES << " queries on 'id' (index avg over " << INDEX_ROUNDS << " runs)\n";
    cout << "Matches      : " << linearMatches << " (linear) / " << indexMatches << " (indexed)\n";
    cout << "---------------------------------------------------\n";
    cout << fixed;
    cout << "Linear Scan  : " << setprecision(3) << linearMs << " ms  (O(N) per lookup)\n";
    cout << "Hash Index   : " << setprecision(4) << indexMs << " ms (" << setprecision(1) << indexUs << " us)  (O(1) avg per lookup)\n";
    if (indexMs > 0.0) {
        cout << "Speedup      : " << setprecision(1) << (linearMs / indexMs) << "x faster\n";
    } else {
        cout << "Speedup      : Too fast to measure (< 0.0001 ms)\n";
    }
    cout << defaultfloat;
    cout << "===================================================\n\n";
}

int main() {
    vector<map<string, string>> table;
    IndexMap indexes;

    loadTable(DB_FILE, table);
    rebuildAllIndexes(table, indexes);

    cout << "\nDataVault: Mini In-Memory Database (Week 3)\n";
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
            cout << "  INSERT key=value ...                                           - Add a record\n";
            cout << "  INDEX field  (or CREATE INDEX field)                           - Build hash index on a field\n";
            cout << "  SELECT ALL [ORDER BY field [ASC|DESC]] [LIMIT K]               - Show all records\n";
            cout << "  SELECT WHERE f=v [AND f2=v2] [ORDER BY f [ASC|DESC]] [LIMIT K] - Filter records\n";
            cout << "  UPDATE WHERE field=value SET field2=value2                     - Update matching records\n";
            cout << "  DELETE WHERE field=value [AND field2=value2]                   - Delete matching records\n";
            cout << "  BENCHMARK N                                                    - Benchmark N records (e.g. 50000)\n";
            cout << "  HELP                                                           - List all commands\n";
            cout << "  QUIT                                                           - Save and exit\n";
        }
        else if (cmd == "INDEX" || cmd == "CREATE") {
            string field = "";
            if (cmd == "INDEX" && parts.size() == 2) {
                field = parts[1];
            } else if (cmd == "CREATE" && parts.size() == 3 && toUpper(parts[1]) == "INDEX") {
                field = parts[2];
            }

            if (!field.empty()) {
                buildIndex(field, table, indexes);
                cout << "Index created on '" << field << "' (" << indexes[field].size()
                     << " unique value(s)).\n";
            } else {
                cout << "Usage: INDEX field  (or CREATE INDEX field)\n";
            }
        }
        else if (cmd == "BENCHMARK") {
            if (parts.size() == 2) {
                try {
                    int n = stoi(parts[1]);
                    runBenchmark(n);
                } catch (...) {
                    cout << "Error: Invalid number '" << parts[1] << "'. Usage: BENCHMARK 50000\n";
                }
            } else {
                cout << "Usage: BENCHMARK N   (Example: BENCHMARK 50000)\n";
            }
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
                size_t newIdx = table.size();
                table.push_back(row);

                // Keep active indexes in sync in O(1)
                for (auto& p : indexes) {
                    auto it = row.find(p.first);
                    if (it != row.end()) {
                        p.second[it->second].push_back(newIdx);
                    }
                }
                cout << "Inserted!\n";
            }
        }
        else if (cmd == "SELECT") {
            if (parts.size() < 2) {
                cout << "Error: Try 'SELECT ALL' or 'SELECT WHERE field=value'\n";
                continue;
            }

            vector<map<string, string>> result;
            int idx = 2;
            string sub = toUpper(parts[1]);

            if (sub == "ALL") {
                result = table;
            }
            else if (sub == "WHERE") {
                vector<pair<string, string>> conditions;
                if (!parseConditions(parts, idx, conditions)) {
                    cout << "Usage: SELECT WHERE field=value [AND field2=value2] [ORDER BY field ASC|DESC] [LIMIT K]\n";
                    continue;
                }

                // Check if any condition field has an active hash index
                int indexedCond = -1;
                for (int i = 0; i < (int)conditions.size(); i++) {
                    if (indexes.count(conditions[i].first)) {
                        indexedCond = i;
                        break;
                    }
                }

                if (indexedCond != -1) {
                    // O(1) hash index lookup
                    string field = conditions[indexedCond].first;
                    string val = conditions[indexedCond].second;
                    auto it = indexes[field].find(val);
                    if (it != indexes[field].end()) {
                        for (size_t rowIdx : it->second) {
                            if (matches(table[rowIdx], conditions)) {
                                result.push_back(table[rowIdx]);
                            }
                        }
                    }
                    cout << "[Used hash index on '" << field << "']\n";
                } else {
                    // Linear scan
                    for (const auto& row : table) {
                        if (matches(row, conditions)) {
                            result.push_back(row);
                        }
                    }
                }
            }
            else {
                cout << "Error: Try 'SELECT ALL' or 'SELECT WHERE field=value'\n";
                continue;
            }

            // Optional ORDER BY field [ASC|DESC] and LIMIT K
            string orderField = "";
            bool descending = false;
            int limitCount = -1;
            bool parseOk = true;

            while (idx < (int)parts.size()) {
                string kw = toUpper(parts[idx]);
                if (kw == "ORDER") {
                    if (idx + 2 < (int)parts.size() && toUpper(parts[idx + 1]) == "BY") {
                        orderField = parts[idx + 2];
                        idx += 3;
                        if (idx < (int)parts.size()) {
                            string dir = toUpper(parts[idx]);
                            if (dir == "ASC") {
                                descending = false;
                                idx++;
                            } else if (dir == "DESC") {
                                descending = true;
                                idx++;
                            }
                        }
                    } else {
                        cout << "Error: Invalid ORDER BY syntax. Use: ORDER BY field [ASC|DESC]\n";
                        parseOk = false;
                        break;
                    }
                }
                else if (kw == "LIMIT") {
                    if (idx + 1 < (int)parts.size()) {
                        try {
                            limitCount = stoi(parts[idx + 1]);
                            if (limitCount < 0) throw invalid_argument("negative");
                            idx += 2;
                        } catch (...) {
                            cout << "Error: Invalid LIMIT value '" << parts[idx + 1] << "'.\n";
                            parseOk = false;
                            break;
                        }
                    } else {
                        cout << "Error: Missing number after LIMIT.\n";
                        parseOk = false;
                        break;
                    }
                }
                else {
                    cout << "Error: Unexpected token '" << parts[idx] << "'.\n";
                    parseOk = false;
                    break;
                }
            }

            if (!parseOk) continue;

            // Apply ORDER BY sorting
            if (!orderField.empty()) {
                sort(result.begin(), result.end(),
                     [&](const map<string, string>& a, const map<string, string>& b) {
                         string va = a.count(orderField) ? a.at(orderField) : "";
                         string vb = b.count(orderField) ? b.at(orderField) : "";

                         double na, nb;
                         bool bothNum = isNumber(va, na) && isNumber(vb, nb);

                         if (bothNum) {
                             return descending ? (na > nb) : (na < nb);
                         }
                         return descending ? (va > vb) : (va < vb);
                     });
            }

            // Apply LIMIT
            if (limitCount >= 0 && (int)result.size() > limitCount) {
                result.resize(limitCount);
            }

            showTable(result);
        }
        else if (cmd == "UPDATE") {
            if (parts.size() >= 5 && toUpper(parts[1]) == "WHERE") {
                int idx = 2;
                vector<pair<string, string>> conditions;
                if (!parseConditions(parts, idx, conditions)) {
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
                if (updated > 0 && !indexes.empty()) {
                    rebuildAllIndexes(table, indexes);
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
                    if (deleted > 0 && !indexes.empty()) {
                        rebuildAllIndexes(table, indexes);
                    }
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
