# select
Select the Redis database to use.

`bool redis_client::select(int64 index);`

## Arguments:
* int64 index: the database index (0-15 by default).

## Returns:
bool: true if successful.

## Remarks:
Redis supports multiple databases. By default, the client connects to database 0.
