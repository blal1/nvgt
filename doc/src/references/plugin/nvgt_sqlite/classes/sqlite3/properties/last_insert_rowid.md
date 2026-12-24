# last_insert_rowid
The number of the row that was added by the most recent successful INSERT. If the table has an INTEGER PRIMARY KEY column, this is the value of that column.

`int64 sqlite3::last_insert_rowid;`

## Remarks:
This property is both readable and writable. Setting it changes the value that will be returned by subsequent reads, but does not affect the database.
