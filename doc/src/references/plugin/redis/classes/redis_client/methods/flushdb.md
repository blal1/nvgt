# flushdb
Delete all keys in the current database.

`bool redis_client::flushdb();`

## Returns:
bool: true if successful.

## Remarks:
Warning: This is a destructive operation that cannot be undone!
