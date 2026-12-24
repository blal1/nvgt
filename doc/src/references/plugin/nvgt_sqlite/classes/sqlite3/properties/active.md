# active
Whether the object has a database connection.

`const bool sqlite3::active;`

## Remarks:
This is also true after `open()` has failed, as SQLite keeps the connection to describe the error. Check the return value of `open()` instead. After `close()` it is false.
