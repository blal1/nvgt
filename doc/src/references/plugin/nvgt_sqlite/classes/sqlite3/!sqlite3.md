# sqlite3
Represents a connection to a SQLite database.

1. `sqlite3();`
2. `sqlite3(const string&in filename, int mode = 6);`

## Arguments (2):
* const string&in filename: the path to the database file. Use ":memory:" for a database that only exists in memory.
* int mode = 6: open flags. The default is SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE.

## Remarks:
The second constructor opens the database immediately, but can't return an error. Check that `get_last_error()` returns SQLITE_OK afterwards, or use the first constructor and check what `open()` returns. The `active` property is true even if opening the file has failed, so it doesn't help here.

Common open modes (from sqlite3constants.nvgt):
* SQLITE_OPEN_READONLY (1): open an existing database for reading.
* SQLITE_OPEN_READWRITE (2): open an existing database for reading and writing.
* SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE (6): the same, but create the file if it doesn't exist.

The database is closed when the object is destroyed.

SQLite saves to disk after each statement that changes something, which takes time. If you have many changes, put them between `db.execute("BEGIN");` and `db.execute("COMMIT");`, so that they are saved together.

## Example:
```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "sqlite3constants.nvgt"

void main() {
	sqlite3 db;
	if (db.open(":memory:") != SQLITE_OK) {
		println("Error: " + db.get_last_error_text());
		return;
	}
	db.execute("CREATE TABLE numbers (value INTEGER)");
	db.execute("BEGIN");
	for (int i = 1; i <= 100; i++) db.execute("INSERT INTO numbers VALUES (" + i + ")");
	db.execute("COMMIT");
	string[][] rows;
	db.execute("SELECT sum(value) FROM numbers", rows);
	println("The sum is " + rows[0][0]);
}
```
