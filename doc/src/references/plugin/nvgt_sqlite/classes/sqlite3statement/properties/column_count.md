# column_count
The number of columns in the result set.

`const int sqlite3statement::column_count;`

## Remarks:
For statements that don't return data (INSERT, UPDATE, DELETE), this returns 0.
