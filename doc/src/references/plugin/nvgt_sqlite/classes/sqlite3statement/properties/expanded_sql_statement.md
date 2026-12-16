# expanded_sql_statement
The SQL text with bound parameters expanded to their values.

`const string expanded_sql_statement;`

## Remarks:
This is useful for debugging to see the actual query that will be executed.

## Example:
```nvgt
sqlite3statement@ stmt = db.prepare("SELECT * FROM users WHERE id = ?");
stmt.bind_int(1, 42);
println(stmt.expanded_sql_statement);  // Prints: SELECT * FROM users WHERE id = 42
```
