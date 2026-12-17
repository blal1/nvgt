# debug_break
Triggers a breakpoint in the NVGT script debugger.

`void debug_break();`

## Remarks:
When running a script with the NVGT debugger attached (using the `-d` or `--debug` command-line option), calling this function pauses execution and enters the interactive debugger console, allowing you to inspect variables, step through code, and examine the call stack.

If the debugger is not attached (such as in a compiled executable), this function does nothing.

This is useful for programmatically triggering a debug session at a specific point in your code, complementing breakpoints set via `debug_add_file_breakpoint()` and `debug_add_func_breakpoint()`.

## Example:
```nvgt
void main() {
	int value = 42;
	
	// Pause here to inspect 'value' in the debugger
	debug_break();
	
	// Continue with the rest of the program
	screen_reader_speak("Value is " + value, true);
}
```
