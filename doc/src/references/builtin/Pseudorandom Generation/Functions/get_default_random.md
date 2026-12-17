# get_default_random
Get the current default random number generator.

`random_interface@ get_default_random();`

## Returns:
random_interface@: a handle to the default random number generator.

## Remarks:
The default random generator is used by global functions like `random()`, `random_bool()`, and `random_character()`. By default, this is a `random_pcg` instance.

You can change the default generator using `set_default_random()` to use a different algorithm or to provide your own implementation.

The returned handle can be used to call methods directly on the default generator, such as saving and restoring its state.

## Example:
```NVGT
void main() {
	// Get the default generator
	random_interface@ rng = get_default_random();
	
	// Save its state
	string state = rng.get_state();
	
	// Generate some numbers
	int a = random(1, 100);
	int b = random(1, 100);
	
	// Restore state
	rng.set_state(state);
	
	// Generate the same numbers again
	int c = random(1, 100);
	int d = random(1, 100);
	
	alert("First pair", a + ", " + b);
	alert("Second pair", c + ", " + d);
	alert("Match", (a == c && b == d) ? "yes" : "no");
}
```
