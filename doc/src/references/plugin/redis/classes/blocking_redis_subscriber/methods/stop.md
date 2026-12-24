# stop
Stop the subscriber and disconnect.

`void blocking_redis_subscriber::stop();`

## Remarks:
Signals the background thread to stop, unsubscribes from all channels, and disconnects from Redis. The script waits until the thread has ended, which can take around half a second.

Messages that have already arrived can still be collected afterwards. An object that is no longer referenced stops by itself.
