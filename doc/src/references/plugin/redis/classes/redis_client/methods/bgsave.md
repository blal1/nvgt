# bgsave
Asynchronously save the database to disk in the background.

`bool redis_client::bgsave();`

## Returns:
bool: true if the background save was started successfully.

## Remarks:
Use lastsave() to check when the save completed.
