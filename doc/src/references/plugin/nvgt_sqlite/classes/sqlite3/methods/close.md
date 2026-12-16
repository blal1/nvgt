# close
Close the database connection.

`int sqlite3::close();`

## Returns:
int: SQLITE_OK on success, or an error code if there are unfinalized prepared statements or unfinished backups.

## Remarks:
It's good practice to close the database when you're done with it, though the destructor will also close it automatically.
