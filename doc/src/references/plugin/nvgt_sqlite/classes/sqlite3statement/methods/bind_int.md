# bind_int
Bind a 32-bit integer value to a parameter.

`int sqlite3statement::bind_int(int index, int value);`

## Arguments:
* int index: the parameter index (1-based).
* int value: the integer value to bind.

## Returns:
int: SQLITE_OK on success.
