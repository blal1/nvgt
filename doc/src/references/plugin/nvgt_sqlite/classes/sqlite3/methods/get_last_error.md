# get_last_error
Get the result code of the most recent operation.

`int sqlite3::get_last_error();`

## Returns:
int: the SQLite result code (see sqlite3constants.nvgt for values), or -1 if no database is open.

## Remarks:
This isn't always an error. After a successful operation it is SQLITE_OK, or SQLITE_ROW or SQLITE_DONE after a statement was executed.
