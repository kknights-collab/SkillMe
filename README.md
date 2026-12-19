## Example Usage

### Session 1: Insert, Filter, Update, Delete & Auto-Save
```text
No existing database file found. Starting fresh.

DataVault: Mini In-Memory Database (Week 2)
Type HELP to see all available commands.

db> INSERT name=Asha age=21 city=Pune
Inserted!
db> INSERT name=Rohan age=24 city=Delhi
Inserted!
db> INSERT name=Meera age=21 city=Mumbai
Inserted!
db> SELECT WHERE age=21
+-----+--------+-------+
| age | city   | name  |
+-----+--------+-------+
| 21  | Pune   | Asha  |
+-----+--------+-------+
| 21  | Mumbai | Meera |
+-----+--------+-------+
2 row(s) found.
db> SELECT WHERE age=21 AND name=Asha
+-----+------+------+
| age | city | name |
+-----+------+------+
| 21  | Pune | Asha |
+-----+------+------+
1 row(s) found.
db> UPDATE WHERE name=Rohan SET city=Bangalore
Updated 1 row(s).
db> DELETE WHERE name=Meera
Deleted 1 row(s).
db> SELECT ALL
+-----+-----------+-------+
| age | city      | name  |
+-----+-----------+-------+
| 21  | Pune      | Asha  |
+-----+-----------+-------+
| 24  | Bangalore | Rohan |
+-----+-----------+-------+
2 row(s) found.
db> QUIT
Saved 2 record(s) to database.txt.
Bye!
```
### Session 2: Restart and Auto-Load
```text 
Loaded 2 record(s) from database.txt.

DataVault: Mini In-Memory Database (Week 2)
Type HELP to see all available commands.

db> SELECT ALL
+-----+-----------+-------+
| age | city      | name  |
+-----+-----------+-------+
| 21  | Pune      | Asha  |
+-----+-----------+-------+
| 24  | Bangalore | Rohan |
+-----+-----------+-------+
2 row(s) found.
db> QUIT
Saved 2 record(s) to database.txt.
Bye!
