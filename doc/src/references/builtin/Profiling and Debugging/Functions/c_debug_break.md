# c_debug_break
Triggers a breakpoint in a native debugger attached to NVGT.

1. `void c_debug_break();`
2. `void c_debug_break(const string& in message);`

## Arguments (2):
* const string& in message: text to send to the debugger before breaking.

## Remarks:
Unlike `debug_break()`, which works with NVGT's own script debugger, this function is for a C++ debugger such as Visual Studio, GDB or LLDB. It is useful to people who work on the engine or on a plugin and want to stop at a known place in a script.

It only does something in debug builds of NVGT. In the released builds it normally does nothing, whether a debugger is attached or not.

## Example:
```NVGT
void main() {
	if (is_debugger_present())
		c_debug_break("About to load the map");
	alert("Example", "The script goes on after the breakpoint.");
}
```
