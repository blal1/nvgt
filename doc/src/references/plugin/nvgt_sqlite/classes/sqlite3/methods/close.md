# close
Close the database connection.

`int sqlite3::close();`

## Returns:
int: SQLITE_OK on success, or -1 if no database is open.

## Remarks:
The database is also closed when the object is destroyed. If statements that you prepared still exist, SQLite keeps the file open until the last one is destroyed.
