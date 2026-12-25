# subscribe
Start subscribing to channels.

`bool blocking_redis_subscriber::subscribe(string[]@ channels);`

## Arguments:
* string[]@ channels: an array of channel names to subscribe to.

## Returns:
bool: true if the background thread was started, false if the array is empty or the subscriber is already running.

## Remarks:
This starts a background thread that connects to Redis and subscribes to the specified channels. Messages are collected internally and can be retrieved with get_messages().

The connection is made in the background, so true doesn't mean that it has succeeded. If it fails, last_error receives the reason after at most a few seconds. Messages published before the subscription is complete are missed.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
