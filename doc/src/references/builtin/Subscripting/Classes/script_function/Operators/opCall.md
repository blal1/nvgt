# opCall
Call the function by writing parentheses after the script_function object.

`dictionary@ script_function::opCall(dictionary@ args, string[]@ errors = null, int max_statement_count = 0);`

## Arguments:
* dictionary@ args: the arguments, keyed by their position as strings starting at "1", or null for a function without parameters.
* string[]@ errors = null: if given, receives a description of the error if the call fails.
* int max_statement_count = 0: the most statements the function may run before it is stopped, or 0 to use the setting of the module.

## Returns:
dictionary@: a dictionary that holds the return value under the key "0", or null if the call failed.

## Remarks:
This does exactly the same as the call method, where everything is described in detail.

## Example:
```NVGT
void main() {
	script_module@ mod = script_get_module("example", 2);
	mod.add_section("example", "int add(int a, int b) { return a + b; }");
	mod.build();
	script_function@ add = mod.get_function_by_name("add");
	dictionary@ result = add({{"1", 2}, {"2", 3}});
	alert("Sum", int(result["0"])); // 5
}
```
