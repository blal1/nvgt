# column_type
Get the data type of a column value.

`int sqlite3statement::column_type(int index);`

## Arguments:
* int index: the column index (0-based).

## Returns:
int: the SQLite type code (from sqlite3constants.nvgt):
* SQLITE_INTEGER (1)
* SQLITE_FLOAT (2)
* SQLITE3_TEXT (3)
* SQLITE_BLOB (4)
* SQLITE_NULL (5)

## Remarks:
This returns the type of the current value, not the declared column type. SQLite uses dynamic typing.
