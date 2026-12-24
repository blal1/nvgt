# random64
Generate a random 64-bit integer within a range.

`int64 random64(int64 min, int64 max);`

## Arguments:
* int64 min: the minimum value (inclusive).
* int64 max: the maximum value (inclusive).

## Returns:
int64: a random integer between min and max, or min if max is less than min.

## Remarks:
This function generates 64-bit random integers, allowing for a much larger range than the standard `random()` function which is limited to 32-bit integers.

The function uses an internal xorshift generator that is separate from the default random generator used by `random()`. It has a random seed and can't be seeded or replaced from a script, so its results are never reproducible.

## Example:
```NVGT
void main() {
	// Generate large random numbers
	int64 large = random64(1000000000000, 9999999999999);
	alert("Large random", large);
	// Generate a random number in a 64-bit range
	int64 huge = random64(-9223372036854775807, 9223372036854775807);
	alert("Huge random", huge);
}
```
