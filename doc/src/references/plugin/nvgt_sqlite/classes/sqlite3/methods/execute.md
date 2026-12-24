# execute
Execute one or more SQL statements.

`int sqlite3::execute(const string&in sql, string[][]@+ results = null);`

## Arguments:
* const string&in sql: one or more SQL statements separated by semicolons.
* string[][]@+ results = null: optional 2D array to receive query results. Each inner array represents a row.

## Returns:
int: SQLITE_OK on success, or an error code. If no database is open, this is SQLITE_MISUSE.

## Remarks:
This is a convenience method for executing simple SQL. Use prepare() for queries with values that vary, especially if a player could have chosen them.

The rows of all SELECT statements in the text are added to the end of the array. It isn't emptied first, so clear it yourself if you use the same array again. All values are strings, and NULL becomes an empty string.

If a statement fails, those after it are not executed, but those before it remain in effect.

## Example:
```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "sqlite3constants.nvgt"

void main() {
	sqlite3 db(":memory:");
	db.execute("CREATE TABLE test (id INTEGER, name TEXT)");
	db.execute("INSERT INTO test VALUES (1, 'one'), (2, 'two')");
	string[][] rows;
	if (db.execute("SELECT id, name FROM test", rows) != SQLITE_OK) println(db.get_last_error_text());
	for (uint i = 0; i < rows.length(); i++)
		println("Row " + i + ": id=" + rows[i][0] + ", name=" + rows[i][1]);
}
```
