# execute
Execute an arbitrary Redis command.

`redis_value@ redis_client::execute(string[]@ args);`

## Arguments:
* string[]@ args: an array where the first element is the command name and subsequent elements are arguments.

## Returns:
redis_value@: the result of the command, or null if there is no connection, it was lost, or the array is empty.

## Remarks:
This method allows you to execute any Redis command, including those that have no method of their own.

If the server refuses the command, the result isn't null and `last_error` is empty, but the is_error property of the result is true and get_string() gives the message.

Each element of the array is sent as a single argument, whatever characters it contains, so text from a player can't turn into another command as long as it isn't used as the first element.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	// Execute ECHO command
	string[] cmd = {"ECHO", "Hello, Redis!"};
	redis_value@ result = r.execute(cmd);
	if (result is null) println("Failed: " + r.last_error);
	else println(result.get_string()); // Hello, Redis!
	// Execute CLIENT INFO
	string[] cmd2 = {"CLIENT", "INFO"};
	redis_value@ info = r.execute(cmd2);
	if (info !is null) println(info.get_string());
	r.disconnect();
}
```
