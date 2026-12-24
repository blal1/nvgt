# column_decltype
Get the declared type of a result column.

`string sqlite3statement::column_decltype(int index);`

## Arguments:
* int index: the column index (0-based).

## Returns:
string: the declared type from the CREATE TABLE statement (e.g., "INTEGER", "TEXT"), or an empty string if the column is the result of an expression.
