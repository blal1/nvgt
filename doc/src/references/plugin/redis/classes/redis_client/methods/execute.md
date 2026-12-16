# execute
Execute an arbitrary Redis command.

`redis_value@ redis_client::execute(string[]@ args);`

## Arguments:
* string[]@ args: an array where the first element is the command name and subsequent elements are arguments.

## Returns:
redis_value@: the result of the command.

## Remarks:
This method allows you to execute any Redis command, including commands not directly supported by wrapper methods.

## Example:
```nvgt
// Execute ECHO command
string[] cmd = {"ECHO", "Hello, Redis!"};
redis_value@ result = r.execute(cmd);
println(result.get_string());
// Execute CLIENT INFO
string[] cmd2 = {"CLIENT", "INFO"};
redis_value@ info = r.execute(cmd2);
println(info.get_string());
```
