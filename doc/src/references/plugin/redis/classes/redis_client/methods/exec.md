# exec
Execute all commands queued after MULTI.

`redis_value@ redis_client::exec();`

## Returns:
redis_value@: an array with the result of each queued command, or null if there is no connection or it was lost.

## Remarks:
If the transaction didn't take place because a key passed to watch() has changed, the result is a null array. It isn't a null handle: is_array is true and is_nil is false, but get_array() throws an exception. Use try and catch around get_array() to notice this, as in the example of watch().

If one of the queued commands wasn't valid, the result is an error, for which is_error is true.

See multi() for an example.
