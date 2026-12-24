# redis_value
An answer of a Redis server, which can be of different types.

`redis_value@ redis_value();`

## Remarks:
Redis commands can return various types of values: strings, integers, arrays, errors, or nil. The redis_value class wraps these responses and provides methods to check the type and extract the value.

Use the `is_*` properties to check the type, then use the appropriate `get_*` method to extract the value.

The methods that return a redis_value return a null handle if no answer arrived at all. Check for that first, then for is_error.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.del("queue");
	r.rpush("queue", "first");
	r.rpush("queue", "second");
	string[] command = {"LRANGE", "queue", "0", "-1"};
	redis_value@ result = r.execute(command);
	if (result is null) println("No answer: " + r.last_error);
	else if (result.is_error) println("The server refused: " + result.get_string());
	else if (result.is_array) {
		redis_value@[]@ items = result.get_array();
		for (uint i = 0; i < items.length(); i++) println(items[i].get_string());
	}
	r.del("queue");
	r.disconnect();
}
```
