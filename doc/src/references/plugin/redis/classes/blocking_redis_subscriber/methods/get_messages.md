# get_messages
Get and clear all pending messages from a channel.

`string[]@ blocking_redis_subscriber::get_messages(const string&in channel);`

## Arguments:
* const string&in channel: the channel name to retrieve messages from.

## Returns:
string[]@: an array of messages. The internal message buffer for this channel is cleared after calling this method.
