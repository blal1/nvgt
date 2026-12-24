# random_generator
An interface to implement in a script class that generates random numbers in its own way.

```NVGT
interface random_generator {
	uint next();
	float nextf();
	int range(int min, int max);
	bool next_bool(int percent = 50);
	string next_character(const string&in min, const string&in max);
}
```

## Remarks:
All five methods have to be implemented. They should behave like the methods of the same names in `random_interface`.

An instance of your class can be passed to `set_default_random()`, so that `random()` and the related functions use it, and to the `random` and `shuffle` methods of an array.

When it is the default generator, the engine calls only two of the methods: `random_float()` uses nextf, and everything else, including `random_bool()` and `random_character()`, uses range. The result of range must stay between min and max inclusive, or shuffling an array fails with an exception.

A script generator has no state that the engine can read, so while one is the default, `random_get_state()` returns an empty string and `random_set_state()` returns false. `random64()` doesn't use the default generator, so it is not affected.

A generator that isn't random at all can be useful for testing, because it lets you force each outcome of an event that normally depends on chance.

## Example:
```NVGT
// Always returns the lowest possible numbers, for example to test what happens when every die rolls a 1.
class unlucky : random_generator {
	uint next() { return 0; }
	float nextf() { return 0; }
	int range(int min, int max) { return min; }
	bool next_bool(int percent = 50) { return range(0, 99) < percent; }
	string next_character(const string&in min, const string&in max) { return min; }
}

int roll_dice() {
	return random(1, 6) + random(1, 6);
}

void main() {
	alert("A normal roll", roll_dice());
	random_interface@ normal = get_default_random();
	set_default_random(unlucky());
	alert("An unlucky roll", roll_dice()); // 2
	set_default_random(normal);
}
```
