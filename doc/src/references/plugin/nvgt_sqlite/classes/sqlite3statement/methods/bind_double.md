# bind_double
Bind a floating-point value to a parameter.

`int sqlite3statement::bind_double(int index, double value);`

## Arguments:
* int index: the parameter index (1-based).
* double value: the floating-point value to bind.

## Returns:
int: SQLITE_OK on success.
