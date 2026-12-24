# Pipelines
Collect several commands and run them together.

1. `bool redis_client::pipeline_begin();`
2. `bool redis_client::pipeline_add(string[]@ args);`
3. `redis_value@[]@ redis_client::pipeline_execute();`

## Arguments:
* string[]@ args (2): the name of the command followed by its arguments, as with execute().

## Returns:
* pipeline_begin: true if successful, false if there is no connection.
* pipeline_add: true if the command was added, false if pipeline_begin() hasn't been called or the array is empty.
* pipeline_execute: the result of each command, in the order they were added. The array is empty if pipeline_begin() hasn't been called or there is no connection.

## Remarks:
Nothing is sent before pipeline_execute(). Only commands passed to pipeline_add() are collected. Methods such as set() still run at once.

The commands are currently sent one after the other, each waiting for the answer to the one before, so a pipeline isn't faster than separate calls. It isn't a transaction either: commands of other clients can come in between. Use multi() if that matters.

If the connection breaks in the middle, the array contains only the results up to that point, and `last_error` holds the reason.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.pipeline_begin();
	string[] first = {"SET", "lives", "3"};
	string[] second = {"DECR", "lives"};
	r.pipeline_add(first);
	r.pipeline_add(second);
	redis_value@[]@ results = r.pipeline_execute();
	for (uint i = 0; i < results.length(); i++) {
		if (results[i].is_error) println("Error: " + results[i].get_string());
		else println(results[i].get_string()); // OK, then 2.
	}
	r.del("lives");
	r.disconnect();
}
```
