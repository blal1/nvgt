# open
Open a database file.

`int sqlite3::open(const string&in filename, int mode = 6);`

## Arguments:
* const string&in filename: the path to the database file, or ":memory:" for an in-memory database.
* int mode = 6: open flags (see sqlite3constants.nvgt for available flags).

## Returns:
int: SQLITE_OK (0) on success, or an error code.

## Remarks:
If the object has a database open already, that one is closed first. Use get_last_error_text() for a description of any errors.

SQLite doesn't look at the contents of the file yet. If it isn't a database, you get SQLITE_NOTADB from the first statement you execute.
