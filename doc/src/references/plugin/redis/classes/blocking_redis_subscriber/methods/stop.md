# stop
Stop the subscriber and disconnect.

`void blocking_redis_subscriber::stop();`

## Remarks:
Signals the background thread to stop, unsubscribes from all channels, and disconnects from Redis.
