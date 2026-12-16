# unwatch
Stop watching all keys.

`bool redis_client::unwatch();`

## Returns:
bool: true if successful.

## Remarks:
Clears the watch list. Called automatically when EXEC or DISCARD is executed.
