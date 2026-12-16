# publish
Publish a message to a channel.

`int64 redis_client::publish(const string&in channel, const string&in message);`

## Arguments:
* const string&in channel: the channel name to publish to.
* const string&in message: the message to publish.

## Returns:
int64: the number of clients that received the message.

## Remarks:
To subscribe to channels, use the blocking_redis_subscriber class.
