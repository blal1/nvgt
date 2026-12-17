# set_default_random
Set the default random number generator.

1. `void set_default_random(random_interface@+ generator);`
2. `void set_default_random(random_generator@+ generator);`

## Arguments:
* random_interface@+ generator: a built-in random generator to use as the default.
* random_generator@+ generator: a script-implemented random generator to use as the default.

## Remarks:
This function changes the random number generator used by global functions like `random()`, `random_bool()`, and `random_character()`.

You can pass any of the built-in generators (`random_pcg`, `random_well`, `random_gamerand`, `random_xorshift`) or your own class that implements the `random_generator` interface.

This is useful for:
* Using a different algorithm with better properties for your use case
* Providing a seeded generator for reproducible random sequences
* Implementing custom random behavior

## Example:
```NVGT
void main() {
	// Use a xorshift generator instead of the default PCG
	random_xorshift@ xorshift = random_xorshift(12345);
	set_default_random(xorshift);
	
	// Now random() uses xorshift
	for (int i = 0; i < 5; i++) {
		alert("Random " + i, random(1, 100));
	}
	
	// Switch back to a fresh PCG
	random_pcg@ pcg = random_pcg();
	set_default_random(pcg);
}
```
