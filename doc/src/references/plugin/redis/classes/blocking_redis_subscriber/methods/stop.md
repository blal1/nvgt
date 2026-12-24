# stop
Stop the subscriber and disconnect.

`void blocking_redis_subscriber::stop();`

## Remarks:
Signals the background thread to stop and disconnects from Redis, which ends the subscriptions. The script waits until the thread has ended, which usually takes less than a tenth of a second, but can take a few seconds while a connection is being made.

Messages that have already arrived can still be collected afterwards. An object that is no longer referenced stops by itself.
