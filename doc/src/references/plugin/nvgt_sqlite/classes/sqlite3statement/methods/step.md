# step
Evaluate the prepared statement.

`int sqlite3statement::step();`

## Returns:
int: SQLITE_ROW (100) if a row of data is available, SQLITE_DONE (101) if the statement has finished executing, or an error code.

## Remarks:
For SELECT queries, call step() repeatedly until it returns SQLITE_DONE. Each SQLITE_ROW result means column data is available to read.

For INSERT, UPDATE, DELETE, and other statements, step() returns SQLITE_DONE on success.

## Example:
```nvgt
sqlite3statement@ stmt = db.prepare("SELECT name FROM users");
int result = stmt.step();
while (result == SQLITE_ROW) {
	println(stmt.column_text(0));
	result = stmt.step();
}
if (result != SQLITE_DONE)
	println("Error: " + db.get_last_error_text());
```
