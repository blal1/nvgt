# random_float
Generate a random floating-point number between 0 and 1.

`float random_float();`

## Returns:
float: a random value between 0.0 (inclusive) and 1.0 (exclusive).

## Remarks:
This function generates a random floating-point number uniformly distributed in the range [0.0, 1.0). The upper bound (1.0) is not included.

To get a number between a minimum and a maximum, use `min + random_float() * (max - min)`.

## Example:
```NVGT
float random_between(float min, float max) {
	return min + random_float() * (max - min);
}

void main() {
	alert("Between 0 and 1", random_float());
	alert("A position between -10 and 10", random_between(-10, 10));
	// An event that has a 0.5% chance to happen, which is too precise for random_bool.
	alert("Rare event", random_float() < 0.005 ? "It happened!" : "Not this time.");
}
```
