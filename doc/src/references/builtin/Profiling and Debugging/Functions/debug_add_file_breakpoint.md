# debug_add_file_breakpoint
Adds a breakpoint at a line of a source file, for the NVGT script debugger.

`void debug_add_file_breakpoint(const string& in filename, int line);`

## Arguments:
* const string& in filename: the name of the source file, without its directory.
* int line: the line number to stop at.

## Remarks:
When the script runs in the NVGT debugger, it pauses each time it reaches that line and you can inspect it. If the debugger isn't running, such as in a compiled game, this function does nothing.

Setting breakpoints from the script is useful when you only want them under certain conditions, or when you don't want to type them again on each run.

## Example:
```NVGT
// Save this as main.nvgt and run it with the --debug option.
void main() {
	debug_add_file_breakpoint("main.nvgt", 6);
	int total = 0;
	for (int i = 1; i <= 3; i++) {
		total += i; // This is line 6, the debugger stops here 3 times.
	}
	alert("Total", total);
}
```
