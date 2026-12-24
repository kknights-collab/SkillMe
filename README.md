# DataVault: Mini In-Memory Database Engine (C++)

A command-line database engine built in C++ for my **SkillMe C++ / Algorithms** internship. Across Weeks 1–3, it evolved from a basic key-value table into a persistent CRUD engine with multi-field hash indexing, sorting, limits, and built-in benchmarking.

## Features
- **Dynamic records:** Stores rows in `std::vector<std::map<std::string, std::string>>`, allowing arbitrary `key=value` fields per record.
- **CRUD with filtering:** Supports `INSERT`, `SELECT ALL`, `SELECT WHERE` (with `AND`), `UPDATE WHERE ... SET`, and `DELETE WHERE`.
- **Sorting & limits:** Supports `ORDER BY field [ASC|DESC]` (numeric-aware) and `LIMIT K`.
- **Multi-field hash indexing:** Build runtime indexes on one or more fields using `INDEX field` (`std::unordered_map<std::string, std::vector<size_t>>`), automatically kept in sync across `INSERT`, `UPDATE`, and `DELETE`.
- **Disk persistence:** Auto-loads from `database.txt` on startup and auto-saves on `QUIT`.
- **Built-in benchmarking:** Compares linear scan vs. hash-index lookups using `<chrono>`.

## Why Indexed Lookups Are Faster
Without an index, finding a record with `SELECT WHERE` requires a linear scan: the engine checks every single row from start to finish, taking $O(N)$ time as the table grows. A hash index built with `std::unordered_map` maps each field value directly to the vector positions (indices) where those records live. During a lookup, the engine hashes the search value and jumps straight to the matching rows in $O(1)$ average time instead of inspecting thousands of unrelated records. The trade-off is extra memory to store the index and slightly more work to keep it synchronized whenever records are inserted, updated, or deleted.

## Supported Commands
| Command | Description | Example |
| :--- | :--- | :--- |
| `INSERT key=value ...` | Add a new record | `INSERT name=Asha age=21 city=Pune` |
| `INDEX field` *(or `CREATE INDEX field`)* | Build a hash index on a field | `INDEX name` |
| `SELECT ALL [ORDER BY f [ASC\|DESC]] [LIMIT K]` | Show all records | `SELECT ALL ORDER BY age DESC` |
| `SELECT WHERE f=v [AND f2=v2] [ORDER BY ...] [LIMIT K]` | Filter records (uses index if available) | `SELECT WHERE name=Asha` |
| `UPDATE WHERE f=v [AND ...] SET f2=v2` | Update matching records | `UPDATE WHERE name=Rohan SET city=Mumbai` |
| `DELETE WHERE f=v [AND ...]` | Delete matching records | `DELETE WHERE name=Meera` |
| `BENCHMARK N` | Time linear scan vs. hash index on `N` records | `BENCHMARK 50000` |
| `HELP` | List all available commands | `HELP` |
| `QUIT` | Save to disk and exit | `QUIT` |

## File Storage Format (`database.txt`)
Records are stored one per line as semicolon-separated `key=value` pairs:
```text
age=21;city=Pune;name=Asha
age=24;city=Mumbai;name=Rohan
```

## Benchmark Results (`BENCHMARK 50000`)
Measured using `chrono::steady_clock` on a default `g++ main.cpp -o main` build (unoptimized):
```text
================ BENCHMARK RESULTS ================
Records      : 50000
Lookups      : 1000 queries on 'id' (index avg over 1000 runs)
Matches      : 1000 (linear) / 1000 (indexed)
---------------------------------------------------
Linear Scan  : 10838.620 ms  (O(N) per lookup)
Hash Index   : 0.0933 ms (93.3 us)  (O(1) avg per lookup)
Speedup      : 116179.5x faster
===================================================
```

## How to Compile & Run
```bash
g++ -std=c++17 -O2 -Wall -Wextra main.cpp -o main
./main        # Linux / macOS
.\main.exe    # Windows PowerShell
```
