# column_text
Get a column value as text.

`string sqlite3statement::column_text(int index);`

## Arguments:
* int index: the column index (0-based).

## Returns:
string: the column value as a string.

## Remarks:
SQLite will convert the value to text if necessary. Call this after step() returns SQLITE_ROW.
