# bgsave
Asynchronously save the database to disk in the background.

`bool redis_client::bgsave();`

## Returns:
bool: true if the background save was started successfully.

## Remarks:
To find out when the save has finished, remember the value of lastsave() before calling this, and wait until it changes.
