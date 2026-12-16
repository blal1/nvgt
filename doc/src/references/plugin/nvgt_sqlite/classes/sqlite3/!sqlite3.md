# sqlite3
Represents a connection to a SQLite database.

```nvgt
sqlite3@ sqlite3();
sqlite3@ sqlite3(const string&in filename, int mode = 6);
```

## Arguments (second overload):
* const string&in filename: the path to the database file. Use ":memory:" for an in-memory database.
* int mode = 6: open flags. The default (6) is SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE.

## Remarks:
The sqlite3 class provides methods for opening and closing database connections, executing SQL statements, and managing prepared statements.

If using the second constructor, the database is opened immediately. Use the first constructor followed by open() for more control over error handling.

Common open modes (from sqlite3constants.nvgt):
* SQLITE_OPEN_READONLY (1): open in read-only mode
* SQLITE_OPEN_READWRITE (2): open for reading and writing
* SQLITE_OPEN_CREATE (4): create the file if it doesn't exist
* SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE (6): typical mode for a writable database

## Example:
```nvgt
// Open an existing database
sqlite3@ db1 = sqlite3("existing.db", SQLITE_OPEN_READWRITE);
// Create a new database
sqlite3@ db2 = sqlite3("new.db", SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE);
// In-memory database
sqlite3@ db3 = sqlite3(":memory:");
// Using open() for error checking
sqlite3@ db4 = sqlite3();
int result = db4.open("data.db");
if (result != SQLITE_OK)
	println("Error: " + db4.get_last_error_text());
```
