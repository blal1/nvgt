# limit
Get or set a run-time limit.

`int sqlite3::limit(int id, int new_value);`

## Arguments:
* int id: the limit category (see sqlite3constants.nvgt for SQLITE_LIMIT_* values).
* int new_value: the new limit value, or a negative number to query the current value without changing it.

## Returns:
int: the previous value of the limit, or -1 if no database is open or there is no limit with this id.

## Remarks:
Limits can be used to control resource usage, such as maximum SQL statement length or maximum number of columns.
