# get_default_random
Get the current default random number generator.

`random_interface@ get_default_random();`

## Returns:
random_interface@: a handle to the default random number generator.

## Remarks:
The default random generator is used by global functions such as `random()`, `random_float()`, `random_bool()` and `random_character()`, and by the `random` and `shuffle` methods of arrays when no generator is passed to them. When a program starts, this is a `random_pcg` instance with a random seed.

You can change the default generator using `set_default_random()`. Keep the handle returned by this function if you want to put the previous generator back afterwards.

The returned handle can be used to call methods directly on the default generator, for example to seed it.

## Example:
```NVGT
void main() {
	// Seed the default generator, so that random() gives the same numbers each time this program runs.
	get_default_random().seed(2024);
	string numbers;
	for (int i = 0; i < 5; i++) numbers += random(1, 100) + " ";
	alert("Run me twice", numbers);
}
```
