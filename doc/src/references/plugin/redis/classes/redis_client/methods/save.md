# save
Synchronously save the database to disk.

`bool redis_client::save();`

## Returns:
bool: true if successful.

## Remarks:
This command blocks all other clients. Use bgsave() for a non-blocking save.
