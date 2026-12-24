# debug_add_func_breakpoint
Adds a breakpoint that is hit when a function is called, for the NVGT script debugger.

`void debug_add_func_breakpoint(const string& in function_name);`

## Arguments:
* const string& in function_name: the name of the function to stop in, without its parameters.

## Remarks:
When the script runs in the NVGT debugger, it pauses when a function with this name is entered, and you can inspect its parameters. If the debugger isn't running, such as in a compiled game, this function does nothing.

Only the name is compared. For a method, give the name of the method without its class, such as "take_damage" and not "player::take_damage". If several classes or overloads have a function with that name, the breakpoint is set in the first one that is called.

## Example:
```NVGT
// Run this with the --debug option.
class player {
	int health = 100;
	void take_damage(int amount) { health -= amount; }
}

void main() {
	debug_add_func_breakpoint("take_damage");
	player p;
	p.take_damage(30); // The debugger stops as this method begins.
	alert("Health", p.health);
}
```
