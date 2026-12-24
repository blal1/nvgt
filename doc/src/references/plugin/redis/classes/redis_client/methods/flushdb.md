# flushdb
Delete all keys in the current database.

`bool redis_client::flushdb();`

## Returns:
bool: true if successful.

## Remarks:
This can't be undone. It also deletes the data of other programs that use the same database.
