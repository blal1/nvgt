# random_interface
The methods shared by all of NVGT's random number generator objects, and the handle type that can refer to any one of them.

1. `random_pcg();`
2. `random_pcg(uint seed);`

`random_well`, `random_gamerand` and `random_xorshift` are created in the same two ways. `random_xorshift` can also be given a `uint64` seed.

## Arguments (2):
* uint seed: the starting point of the generator. Two generators of the same class that are created with the same seed produce the same sequence of numbers.

## Remarks:
You can't create a random_interface itself. You create one of the four generators, `random_pcg`, `random_well`, `random_gamerand` or `random_xorshift`, each of which has its own small topic below this one. A handle to any of them can be stored in a `random_interface@` variable, which is useful for a function that should work with whichever generator it is given. `get_default_random()` also returns this type.

A generator created without a seed is seeded with random bytes from the operating system, so it produces different numbers each time the program runs.

For simple needs you don't have to create a generator at all: the global functions such as `random()` and `random_bool()` use a default generator that NVGT creates and seeds at startup. Create your own when you want a sequence that you can reproduce, or that isn't disturbed by the rest of the program. For example, a level generated with `random_pcg(level_number)` has the same layout each time it is played, no matter how many times `random()` has been called for footsteps or enemy behaviour in the meantime.

Generators are reference types. `random_pcg@ b = a;` makes b refer to the same generator as a, it doesn't copy it. To copy the position of a generator into another one of the same class, pass the result of `get_state()` to `set_state()`.

The arrays in NVGT also accept a generator: `array.random(generator)` picks an element and `array.shuffle(generator)` shuffles the array.

To write your own generator in a script, see the `random_generator` interface.

These classes wrap a public domain library called [rnd.h](https://github.com/mattiasgustavsson/libs/blob/main/rnd.h) by Mattias Gustavsson. Its documentation describes the generators this way: GameRand is very fast, but does not give a great distribution or period length. XorShift is the only one returning a 64-bit value. WELL is an improvement of the often used Mersenne Twister, and has quite a large internal state. PCG is small, fast and has a small state. If you don't have any specific reason, you may default to using PCG.

None of them are suitable for security purposes such as generating passwords or keys. Use `random_bytes()` for that.

## Example:
```NVGT
string five_numbers(random_interface@ generator) {
	string result;
	for (int i = 0; i < 5; i++) result += generator.range(1, 100) + " ";
	return result;
}

void main() {
	// Two generators with the same seed give the same numbers.
	random_pcg first(12345);
	random_pcg second(12345);
	alert("First", five_numbers(first));
	alert("Second", five_numbers(second));
	// The default generator can be replaced for a while, so that random() becomes predictable.
	random_interface@ old_default = get_default_random();
	set_default_random(random_pcg(42));
	int predictable = random(1, 100);
	set_default_random(old_default);
	alert("Predictable", predictable);
}
```
