# bind_param_count
The number of parameters in the prepared statement.

`const int sqlite3statement::bind_param_count;`

## Remarks:
This is the highest parameter index. Named parameters and ? placeholders are both counted, but a name that occurs several times counts once.
