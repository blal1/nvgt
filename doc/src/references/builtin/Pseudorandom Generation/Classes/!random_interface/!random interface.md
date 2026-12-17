# random_interface
Defines the class structure that is available in NVGT's object based pseudorandom number generators. A class specifically called random_interface does not exist in the engine, but instead this reference describes methods available in multiple classes that do exist (see remarks).
1. `random_interface@` (handle)
2. `random_interface@ f(uint seed)`
## Arguments (2):
* uint seed: The number used as the seed/starting point for the RNG, passing the same seed will yield the same sequence of random numbers.
## Remarks
NVGT contains several different pseudorandom number generators which can all be instantiated as many times as the programmer needs.

All random generators (`random_pcg`, `random_well`, `random_gamerand`, `random_xorshift`) are reference-counted handle types (use `@` syntax). They share the same interface methods and are interacted with in the same way, documented here. Small topics explaining the differences for each actual generator are documented below this interface.

You can save and restore the global default random generator using `get_default_random()` and `set_default_random()`. This allows you to temporarily substitute a custom generator for functions like `random()` that use the default.

These classes all wrap a public domain single header library called [rnd.h](https://github.com/mattiasgustavsson/libs/blob/main/rnd.h) by mattiasgustavsson on Github. The explanations for each generator as well as the following more general explanation about all of them were copied verbatim from the comments in that header, as they are able to describe the generators best and already contain links to more details.

The library includes four different generators: PCG, WELL, GameRand and XorShift. They all have different characteristics, and you might want to use them for different things. GameRand is very fast, but does not give a great distribution or period length. XorShift is the only one returning a 64-bit value. WELL is an improvement of the often used Mersenne Twister, and has quite a large internal state. PCG is small, fast and has a small state. If you don't have any specific reason, you may default to using PCG.

## Example
```nvgt
void main() {
	// Create a seeded generator for reproducible results
	random_pcg@ rng = random_pcg(12345);
	for (int i = 0; i < 5; i++)
		alert("Random", "" + rng.range(1, 100));

	// Temporarily replace the default random generator
	random_interface@ old_default = get_default_random();
	random_pcg@ seeded = random_pcg(42);
	set_default_random(seeded);
	// Now random() uses our seeded generator
	int predictable = random(1, 100);
	// Restore the original
	set_default_random(old_default);
}
```
