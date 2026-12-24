# exec
Execute all commands queued after MULTI.

`redis_value@ redis_client::exec();`

## Returns:
redis_value@: an array with the result of each queued command, or null if there is no connection or it was lost.

## Remarks:
If the transaction didn't take place because a key passed to watch() has changed, is_nil of the result is true and get_array() returns an empty array. The result isn't a null handle. The example of watch() shows how to try again.

If one of the queued commands wasn't valid, the result is an error, for which is_error is true.

See multi() for an example.
