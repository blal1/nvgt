# bind_int64
Bind a 64-bit integer value to a parameter.

`int sqlite3statement::bind_int64(int index, int64 value);`

## Arguments:
* int index: the parameter index (1-based).
* int64 value: the 64-bit integer value to bind.

## Returns:
int: SQLITE_OK on success.
