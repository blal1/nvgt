# clear_bindings
Clear all parameter bindings.

`int sqlite3statement::clear_bindings();`

## Returns:
int: SQLITE_OK on success.

## Remarks:
Sets all bound parameters to NULL. Usually called after reset() when you want to rebind all parameters.
