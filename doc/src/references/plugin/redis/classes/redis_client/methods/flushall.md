# flushall
Delete all keys in all databases.

`bool redis_client::flushall();`

## Returns:
bool: true if successful.

## Remarks:
This deletes the data of every program that uses the server, and can't be undone.
