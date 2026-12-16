# column_int
Get a column value as a 32-bit integer.

`int sqlite3statement::column_int(int index);`

## Arguments:
* int index: the column index (0-based).

## Returns:
int: the column value as an integer. Non-numeric values return 0.
