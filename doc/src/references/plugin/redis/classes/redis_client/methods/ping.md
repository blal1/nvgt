# ping
Test the connection to the Redis server.

`string redis_client::ping(const string&in message = "");`

## Arguments:
* const string&in message = "": optional message to echo back.

## Returns:
string: "PONG" if no message was provided, or the message itself if one was provided. Returns an empty string on failure.

## Example:
```nvgt
redis_client@ r = redis_client();
r.connect("localhost", 6379);
println(r.ping());          // Prints: PONG
println(r.ping("Hello!"));  // Prints: Hello!
```
