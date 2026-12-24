# column_int
Get a column value as a 32-bit integer.

`int sqlite3statement::column_int(int index);`

## Arguments:
* int index: the column index (0-based).

## Returns:
int: the column value as an integer. Text that doesn't begin with a number gives 0. If the value doesn't fit in 32 bits, the upper bits are lost, so use column_int64() for large numbers.
