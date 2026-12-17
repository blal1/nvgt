# random_float
Generate a random floating-point number between 0 and 1.

`float random_float();`

## Returns:
float: a random value between 0.0 (inclusive) and 1.0 (exclusive).

## Remarks:
This function generates a random floating-point number uniformly distributed in the range [0.0, 1.0). The upper bound (1.0) is not included.

This is useful for probability calculations, interpolation, and generating random values in custom ranges:
```
// Random float between min and max
float value = min + random_float() * (max - min);
```

## Example:
```NVGT
void main() {
	// Generate several random floats
	for (int i = 0; i < 5; i++) {
		float f = random_float();
		alert("Random float " + i, f);
	}
	
	// Use for probability (30% chance)
	if (random_float() < 0.3) {
		alert("Event", "The 30% event occurred!");
	} else {
		alert("Event", "The 30% event did not occur");
	}
}
```
