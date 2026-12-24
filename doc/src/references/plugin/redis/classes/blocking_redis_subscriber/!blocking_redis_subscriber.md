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

Messages are kept until get_messages() collects them, so call it regularly for each channel. Otherwise they take up more and more memory.

If the connection fails, `last_error` holds the reason. To try again with the same object, call stop() and then subscribe().

## Example:
```NVGT
#pragma plugin redis
void main() {
	show_window("Subscriber");
	blocking_redis_subscriber sub;
	sub.host = "localhost";
	sub.port = 6379;
	string[] channels = {"notifications", "alerts"};
	if (!sub.subscribe(channels)) {
		alert("Error", "Failed to subscribe: " + sub.last_error);
		return;
	}
	// To send something, call publish("notifications", "Hello") with a redis_client in another script.
	while (!key_pressed(KEY_ESCAPE)) {
		wait(10);
		for (uint c = 0; c < channels.length(); c++) {
			if (!sub.has_messages(channels[c])) continue;
			string[]@ messages = sub.get_messages(channels[c]);
			for (uint i = 0; i < messages.length(); i++) screen_reader_speak(channels[c] + ": " + messages[i], false);
		}
		if (!sub.last_error.empty()) {
			alert("Error", sub.last_error);
			break;
		}
	}
	sub.stop();
}
```
