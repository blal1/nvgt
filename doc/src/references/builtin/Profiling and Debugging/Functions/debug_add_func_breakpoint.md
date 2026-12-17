# debug_add_func_breakpoint
Adds a breakpoint that triggers when a specific function is called.

`void debug_add_func_breakpoint(const string& in function_name);`

## Arguments:
* const string& in function_name: the name of the function to break on.

## Remarks:
When running with the NVGT debugger attached, execution will pause whenever the specified function is called, allowing you to inspect parameters and program state at the function entry point.

If the debugger is not attached, this function does nothing.

The function name should match how it appears in the script. For methods, you may need to include the class name (e.g., `"MyClass::my_method"`).

## Example:
```nvgt
void main() {
	// Break whenever the 'process_input' function is called
	debug_add_func_breakpoint("process_input");
	
	// Break on a specific method
	debug_add_func_breakpoint("Player::take_damage");
	
	// Continue execution - debugger will pause when those functions are called
	game_loop();
}
```
