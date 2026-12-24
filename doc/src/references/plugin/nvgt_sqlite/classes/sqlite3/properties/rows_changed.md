# rows_changed
The number of rows modified, inserted, or deleted by the most recent INSERT, UPDATE, or DELETE statement.

`const int64 sqlite3::rows_changed;`

## Remarks:
This only counts changes from the most recently completed statement, not all statements in a transaction.
