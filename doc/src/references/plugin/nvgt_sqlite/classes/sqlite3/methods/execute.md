# execute
Execute one or more SQL statements.

`int sqlite3::execute(const string&in sql, string[][]@ results = null);`

## Arguments:
* const string&in sql: one or more SQL statements separated by semicolons.
* string[][]@ results = null: optional 2D array to receive query results. Each inner array represents a row.

## Returns:
int: SQLITE_OK on success, or an error code.

## Remarks:
This is a convenience method for executing simple SQL. For repeated queries or queries with parameters, use prepare() instead.

When results array is provided, each row from the last SELECT statement is added as a string array.

## Example:
```nvgt
// Execute without results
db.execute("CREATE TABLE test (id INTEGER, name TEXT)");
db.execute("INSERT INTO test VALUES (1, 'one'), (2, 'two')");
// Execute with results
string[][] rows;
db.execute("SELECT * FROM test", rows);
for (uint i = 0; i < rows.length(); i++)
	println("Row " + i + ": id=" + rows[i][0] + ", name=" + rows[i][1]);
```
