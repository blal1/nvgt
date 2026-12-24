# debug_add_func_breakpoint
Adds a breakpoint that is hit when a function is called, for the NVGT script debugger.

`void debug_add_func_breakpoint(const string& in function_name);`

## Arguments:
* const string& in function_name: the name of the function to stop in, without its parameters, such as "take_damage" or "player::take_damage".

## Remarks:
When the script runs in the NVGT debugger, it pauses when a function with this name is entered, and you can inspect its parameters. If the debugger isn't running, such as in a compiled game, this function does nothing.

To stop only in the method of a certain class, or in a function of a certain namespace, write its name before the function with two colons in between, such as "player::take_damage". Without it, the breakpoint is set in the first function of that name that is called, whichever class it belongs to. The same is true if several overloads have the same name, as the parameters aren't compared.

## Example:
```NVGT
// Run this with the --debug option.
class player {
	int health = 100;
	void take_damage(int amount) { health -= amount; }
}

void main() {
	debug_add_func_breakpoint("player::take_damage");
	player p;
	p.take_damage(30); // The debugger stops as this method begins.
	alert("Health", p.health);
}
```
