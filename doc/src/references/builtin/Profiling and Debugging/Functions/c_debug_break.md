# c_debug_break
Triggers a breakpoint in an attached native debugger.

1. `void c_debug_break();`
2. `void c_debug_break(const string& in message);`

## Arguments (2):
* const string& in message: an optional message to display when the breakpoint is hit.

## Remarks:
Unlike `debug_break()` which works with the NVGT script debugger, this function triggers a breakpoint in a native C/C++ debugger such as Visual Studio, GDB, or LLDB. It calls the system's native debug break mechanism.

This is primarily useful for NVGT developers debugging the engine itself, or for advanced users who need to debug at the native code level.

If no debugger is attached, the behavior is platform-dependent - it may be ignored, cause the program to terminate, or trigger a system error dialog.

## Example:
```nvgt
void main() {
	// Trigger native debugger break
	c_debug_break();
	
	// Or with a message
	c_debug_break("Reached critical section");
}
```
