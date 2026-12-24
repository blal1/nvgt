# expanded_sql_statement
The SQL text with bound parameters expanded to their values.

`const string sqlite3statement::expanded_sql_statement;`

## Remarks:
This is useful for debugging to see the actual query that will be executed. Parameters without a value are shown as NULL.

## Example:
```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "sqlite3constants.nvgt"

void main() {
	sqlite3 db(":memory:");
	db.execute("CREATE TABLE users (id INTEGER)");
	sqlite3statement@ query = db.prepare("SELECT * FROM users WHERE id = ?");
	query.bind_int(1, 42);
	println(query.expanded_sql_statement); // SELECT * FROM users WHERE id = 42
}
```
