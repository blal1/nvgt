# bind_blob
Bind binary data (BLOB) to a parameter.

`int sqlite3statement::bind_blob(int index, const string&in data, bool transient = true);`

## Arguments:
* int index: the parameter index (1-based).
* const string&in data: the string to bind.
* bool transient = true: whether SQLite makes its own copy of the string. Always leave this true. Without a copy, SQLite may read memory that is no longer valid when the statement is executed.

## Returns:
int: SQLITE_OK on success, or SQLITE_RANGE if the index is out of range. If the statement is being executed and was not reset, this is SQLITE_MISUSE.

## Remarks:
In NVGT, strings can hold arbitrary binary data. This method preserves null bytes and other non-printable characters.

## Example:
```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "sqlite3constants.nvgt"

void main() {
	sqlite3 db(":memory:");
	db.execute("CREATE TABLE files (data BLOB)");
	sqlite3statement@ insert = db.prepare("INSERT INTO files (data) VALUES (?)");
	insert.bind_blob(1, "a\0b");
	insert.step();
	sqlite3statement@ query = db.prepare("SELECT data FROM files");
	if (query.step() == SQLITE_ROW) println("Length: " + query.column_blob(0).length());
}
```
