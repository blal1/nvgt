# sqlite3statement
Represents a prepared SQL statement that can be executed multiple times with different parameters.

## Remarks:
Prepared statements are created using sqlite3::prepare(). They offer several advantages:
* **Performance**: the SQL is parsed and compiled once, then can be executed many times.
* **Security**: parameter binding prevents SQL injection attacks.
* **Convenience**: easy to work with binary data and NULL values.

The typical workflow is:
1. Create the statement with db.prepare()
2. Bind parameters using bind_* methods
3. Call step() to execute - returns SQLITE_ROW for each result row, or SQLITE_DONE when finished
4. For SELECT queries, use column_* methods to read values
5. Call reset() to reuse the statement with new parameters

## Example:
```nvgt
sqlite3statement@ stmt = db.prepare("SELECT name, score FROM players WHERE score > ?");
stmt.bind_int(1, 1000);  // Parameter indices start at 1
while (stmt.step() == SQLITE_ROW) {
	string name = stmt.column_text(0);  // Column indices start at 0
	int score = stmt.column_int(1);
	println(name + ": " + score);
}
// Reuse with different parameter
stmt.reset();
stmt.clear_bindings();
stmt.bind_int(1, 2000);
while (stmt.step() == SQLITE_ROW) {
	// Process results...
}
```
