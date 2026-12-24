# ping
Test the connection to the Redis server.

`string redis_client::ping(const string&in message = "");`

## Arguments:
* const string&in message = "": optional message to echo back.

## Returns:
string: "PONG" if no message was provided, or the message itself if one was provided. Returns an empty string on failure.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	println(r.ping()); // PONG
	println(r.ping("Hello!")); // Hello!
	r.disconnect();
}
```
