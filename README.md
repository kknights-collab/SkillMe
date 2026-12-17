# SkillMe
## Example Usage
```text
Mini In-Memory Database
Commands: INSERT key=value ... | SELECT ALL | HELP | QUIT

db> HELP
Available commands:
  INSERT key=value ...  - Add a record with any number of fields
  SELECT ALL            - Display all records in an aligned table
  HELP                  - List all implemented commands
  QUIT                  - Exit the program
db> INSERT name=Asha age=21
Inserted!
db> INSERT name=Rohan age=24 city=Pune
Inserted!
db> INSERT name=Meera role=Intern
Inserted!
db> INSERT badpair
Error: Missing '=' in 'badpair'.
db> SELECT ALL
+-----+------+-------+--------+
| age | city | name  | role   |
+-----+------+-------+--------+
| 21  |      | Asha  |        |
+-----+------+-------+--------+
| 24  | Pune | Rohan |        |
+-----+------+-------+--------+
|     |      | Meera | Intern |
+-----+------+-------+--------+
3 row(s) found.
db> QUIT
Bye!
