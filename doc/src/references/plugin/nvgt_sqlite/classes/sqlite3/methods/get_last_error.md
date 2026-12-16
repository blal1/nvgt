# get_last_error
Get the numeric error code from the most recent failed operation.

`int sqlite3::get_last_error();`

## Returns:
int: the SQLite error code (see sqlite3constants.nvgt for values), or -1 if no database is open.
