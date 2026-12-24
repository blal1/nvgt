# prepare
Create a prepared statement from an SQL query.

`sqlite3statement@ sqlite3::prepare(const string&in sql, int&out statement_tail = void);`

## Arguments:
* const string&in sql: the SQL statement to prepare. Can contain parameter placeholders (?, ?1, :name, @name, $name).
* int&out statement_tail = void: optional output parameter that receives the position after the end of the first statement in the text.

## Returns:
sqlite3statement@: the prepared statement, or null if preparation failed or the text contains no statement.

## Remarks:
Values that you bind to the placeholders are never taken as SQL. This is what protects you from players who type SQL into a text field.

Always check whether the returned statement is null, and use get_last_error_text() to find out why.

Only the first statement in the text is prepared. The example shows how to get the others.

## Example:
```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "sqlite3constants.nvgt"

void main() {
	sqlite3 db(":memory:");
	string sql = "SELECT 'first'; SELECT 'second';";
	while (true) {
		int tail;
		sqlite3statement@ statement = db.prepare(sql, tail);
		if (@statement == null) break;
		while (statement.step() == SQLITE_ROW) println(statement.column_text(0));
		sql = sql.substr(tail);
	}
	if (db.get_last_error() != SQLITE_OK) println(db.get_last_error_text());
}
```
