# last_insert_rowid
The rowid of the most recent successful INSERT into a table with an INTEGER PRIMARY KEY.

`int64 last_insert_rowid;`

## Remarks:
This property is both readable and writable. Setting it changes the value that will be returned by subsequent reads, but does not affect the database.
