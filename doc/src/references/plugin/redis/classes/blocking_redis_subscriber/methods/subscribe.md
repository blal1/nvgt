# subscribe
Start subscribing to channels.

`bool blocking_redis_subscriber::subscribe(string[]@ channels);`

## Arguments:
* string[]@ channels: an array of channel names to subscribe to.

## Returns:
bool: true if the subscription was started successfully.

## Remarks:
This starts a background thread that connects to Redis and subscribes to the specified channels. Messages are collected internally and can be retrieved with get_messages().
