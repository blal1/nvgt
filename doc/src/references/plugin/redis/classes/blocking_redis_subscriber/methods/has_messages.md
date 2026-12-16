# has_messages
Check if there are pending messages from a channel.

`bool blocking_redis_subscriber::has_messages(const string&in channel);`

## Arguments:
* const string&in channel: the channel name to check.

## Returns:
bool: true if there are messages waiting to be retrieved.
