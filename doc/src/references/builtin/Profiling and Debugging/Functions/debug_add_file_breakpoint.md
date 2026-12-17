# debug_add_file_breakpoint
Adds a breakpoint at a specific line in a source file for the NVGT script debugger.

`void debug_add_file_breakpoint(const string& in filename, int line);`

## Arguments:
* const string& in filename: the name of the source file where the breakpoint should be set.
* int line: the line number for the breakpoint.

## Remarks:
When running with the NVGT debugger attached, execution will pause when it reaches the specified line in the specified file, allowing you to inspect the program state.

If the debugger is not attached, this function does nothing.

This allows you to programmatically set breakpoints from within your script, which can be useful for conditional debugging or for setting breakpoints based on runtime conditions.

## Example:
```nvgt
void main() {
	// Set a breakpoint in another file
	debug_add_file_breakpoint("game.nvgt", 150);
	
	// Or in the current file
	debug_add_file_breakpoint("main.nvgt", 25);
	
	// Continue execution - debugger will pause when those lines are reached
	run_game();
}
```
