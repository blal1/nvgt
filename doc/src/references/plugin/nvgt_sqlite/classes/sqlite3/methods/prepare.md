# prepare
Create a prepared statement from an SQL query.

`sqlite3statement@ sqlite3::prepare(const string&in sql, int&out statement_tail = void);`

## Arguments:
* const string&in sql: the SQL statement to prepare. Can contain parameter placeholders (?, ?1, :name, @name, $name).
* int&out statement_tail = void: optional output parameter that receives the byte offset of the first character past the end of the first SQL statement in the input string.

## Returns:
sqlite3statement@: the prepared statement, or null if preparation failed.

## Remarks:
Prepared statements are more efficient for repeated queries and protect against SQL injection when used with parameter binding.

Always check if the returned statement is null and use get_last_error_text() to understand any failures.

## Example:
```nvgt
// Simple query
sqlite3statement@ select = db.prepare("SELECT * FROM users WHERE id = ?");
// Named parameters
sqlite3statement@ insert = db.prepare("INSERT INTO users (name, email) VALUES (:name, :email)");
// Using statement_tail for multiple statements
string sql = "SELECT 1; SELECT 2;";
int tail;
sqlite3statement@ stmt1 = db.prepare(sql, tail);
string remaining = sql.substr(tail);
```
