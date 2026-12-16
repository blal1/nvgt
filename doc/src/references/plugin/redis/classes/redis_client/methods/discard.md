# discard
Discard all commands queued after MULTI.

`bool redis_client::discard();`

## Returns:
bool: true if successful.

## Remarks:
Cancels the current transaction and clears the command queue.
