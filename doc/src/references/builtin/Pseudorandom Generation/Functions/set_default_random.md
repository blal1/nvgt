# set_default_random
Set the default random number generator.

1. `void set_default_random(random_interface@ generator);`
2. `void set_default_random(random_generator@ generator);`

## Arguments (1):
* random_interface@ generator: a built-in random generator to use as the default.

## Arguments (2):
* random_generator@ generator: a script-implemented random generator to use as the default.

## Remarks:
This function changes the random number generator used by global functions like `random()`, `random_float()`, `random_bool()`, and `random_character()`, and by the `random` and `shuffle` methods of arrays. `random64()` is not affected.

You can pass any of the built-in generators (`random_pcg`, `random_well`, `random_gamerand`, `random_xorshift`) or your own class that implements the `random_generator` interface.

The generator isn't copied. If you keep a handle to it and use it directly, you advance the same sequence that `random()` takes its numbers from.

This is useful for:
* Using a different algorithm with better properties for your use case
* Providing a seeded generator for reproducible random sequences
* Implementing custom random behavior

## Example:
```NVGT
string five_numbers() {
	string result;
	for (int i = 0; i < 5; i++) result += random(1, 100) + " ";
	return result;
}

void main() {
	random_interface@ old_default = get_default_random();
	// Use a WELL generator with a fixed seed instead of the default PCG.
	random_well well(12345);
	set_default_random(well);
	alert("The same numbers on every run", five_numbers());
	// Switch back to the original generator.
	set_default_random(old_default);
	alert("Different numbers on every run", five_numbers());
}
```
