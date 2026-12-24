# bind_text
Bind a text (string) value to a parameter.

`int sqlite3statement::bind_text(int index, const string&in value, bool transient = true);`

## Arguments:
* int index: the parameter index (1-based).
* const string&in value: the string to bind.
* bool transient = true: whether SQLite makes its own copy of the string. Always leave this true. Without a copy, SQLite may read memory that is no longer valid when the statement is executed.

## Returns:
int: SQLITE_OK on success, or SQLITE_RANGE if the index is out of range. If the statement is being executed and was not reset, this is SQLITE_MISUSE.

## Example:
```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "sqlite3constants.nvgt"

void main() {
	sqlite3 db(":memory:");
	db.execute("CREATE TABLE users (name TEXT)");
	sqlite3statement@ insert = db.prepare("INSERT INTO users (name) VALUES (?)");
	insert.bind_text(1, "Alice");
	if (insert.step() == SQLITE_DONE) println("Inserted " + db.rows_changed + " row");
}
```
