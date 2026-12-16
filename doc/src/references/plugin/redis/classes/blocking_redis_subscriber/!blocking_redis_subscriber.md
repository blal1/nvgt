# blocking_redis_subscriber
A Redis subscriber that listens to pub/sub channels in a background thread.

`blocking_redis_subscriber@ blocking_redis_subscriber();`

## Remarks:
This class allows you to subscribe to Redis pub/sub channels without blocking your main script. The subscriber runs in a separate thread and collects incoming messages, which you can retrieve at any time.

Typical usage:
1. Create a subscriber and configure connection properties.
2. Call subscribe() with an array of channel names.
3. Periodically call has_messages() and get_messages() to retrieve received messages.
4. Call stop() when done.

## Example:
```nvgt
#pragma plugin redis
blocking_redis_subscriber@ sub = blocking_redis_subscriber();
sub.host = "localhost";
sub.port = 6379;
string[] channels = {"notifications", "alerts"};
if (!sub.subscribe(channels)) {
	println("Failed to subscribe: " + sub.last_error);
	return;
}
// In your main loop
while (running) {
	if (sub.has_messages("notifications")) {
		string[]@ msgs = sub.get_messages("notifications");
		for (uint i = 0; i < msgs.length(); i++)
			println("Notification: " + msgs[i]);
	}
	wait(10);
}
sub.stop();
```
