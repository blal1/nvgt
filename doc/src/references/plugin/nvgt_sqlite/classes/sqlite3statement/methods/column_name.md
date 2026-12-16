# column_name
Get the name of a result column.

`string sqlite3statement::column_name(int index);`

## Arguments:
* int index: the column index (0-based).

## Returns:
string: the column name as specified in the query, or the AS alias if one was used.
