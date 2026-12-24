# Data Types

SQLite fundamental data type constants.

## Constants

```nvgt
int SQLITE_INTEGER = 1;  // 64-bit signed integer
int SQLITE_FLOAT = 2;    // 64-bit IEEE floating point number
int SQLITE3_TEXT = 3;    // String (UTF-8, UTF-16LE, or UTF-16BE)
int SQLITE_BLOB = 4;     // Binary large object
int SQLITE_NULL = 5;     // NULL value
```

## Remarks

In SQLite, the type belongs to each value and not to the column, so a column may contain values of different types whatever type it was declared with. The `sqlite3statement::column_type` method returns one of these constants for a value of the current row.

The name `SQLITE3_TEXT` really contains a 3, unlike the others. This is the same in the C library.

## Example

```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "sqlite3constants.nvgt"

string describe_type(int type) {
	if (type == SQLITE_INTEGER) return "an integer";
	if (type == SQLITE_FLOAT) return "a floating-point number";
	if (type == SQLITE3_TEXT) return "text";
	if (type == SQLITE_BLOB) return "binary data";
	if (type == SQLITE_NULL) return "NULL";
	return "unknown";
}

void main() {
	sqlite3 db(":memory:");
	sqlite3statement@ query = db.prepare("SELECT 5, 2.5, 'hello', NULL");
	query.step();
	for (int i = 0; i < query.column_count; i++) println("Column " + i + " is " + describe_type(query.column_type(i)));
}
```
