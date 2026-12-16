# open
Open a database file.

`int sqlite3::open(const string&in filename, int mode = 6);`

## Arguments:
* const string&in filename: the path to the database file, or ":memory:" for an in-memory database.
* int mode = 6: open flags (see sqlite3constants.nvgt for available flags).

## Returns:
int: SQLITE_OK (0) on success, or an error code.

## Remarks:
If a database is already open, you should close it first. Use get_last_error_text() for a description of any errors.
