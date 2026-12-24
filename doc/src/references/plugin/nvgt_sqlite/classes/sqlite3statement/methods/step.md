# step
Execute the prepared statement until it has a row for you or is finished.

`int sqlite3statement::step();`

## Returns:
int: SQLITE_ROW (100) if a row of data is available, SQLITE_DONE (101) if the statement has finished executing, or an error code.

## Remarks:
For SELECT queries, call step() repeatedly until it returns SQLITE_DONE. After each SQLITE_ROW, the values of that row can be read.

For INSERT, UPDATE, DELETE, and other statements, step() returns SQLITE_DONE on success.

## Example:
```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "sqlite3constants.nvgt"

void main() {
	sqlite3 db(":memory:");
	db.execute("CREATE TABLE users (name TEXT)");
	db.execute("INSERT INTO users VALUES ('Alice'), ('Bob')");
	sqlite3statement@ query = db.prepare("SELECT name FROM users");
	int result = query.step();
	while (result == SQLITE_ROW) {
		println(query.column_text(0));
		result = query.step();
	}
	if (result != SQLITE_DONE) println("Error: " + db.get_last_error_text());
}
```
