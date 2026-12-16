# exec
Execute all commands queued after MULTI.

`redis_value@ redis_client::exec();`

## Returns:
redis_value@: the results of all queued commands as an array, or null if the transaction was aborted (e.g., due to a WATCH condition).

## Remarks:
See multi() for usage example.
