# is_unordered
Checks if two floating-point values are unordered (at least one is NaN).

```NVGT
bool is_unordered(float x, float y);
bool is_unordered(double x, double y);
```

## Arguments
* float/double x: the first value.
* float/double y: the second value.

## Returns
bool: true if either x or y (or both) is NaN, false if both are valid numbers.

## Remarks
Two floating-point values are considered unordered if at least one of them is NaN. NaN values cannot be compared meaningfully with any value, including themselves.

This function is useful for checking whether a comparison between two values would be meaningful. If `is_unordered` returns true, then `is_greater`, `is_greater_equal`, `is_less`, `is_less_equal` and `is_less_greater` all return false for the same values.

## Example
```NVGT
void main() {
	double a = 5.0, b = 3.0;
	double nan = sqrt(-1.0); // NaN
	alert("is_unordered", "is_unordered(5, 3) = " + is_unordered(a, b) +
		"\nis_unordered(5, NaN) = " + is_unordered(a, nan) +
		"\nis_unordered(NaN, NaN) = " + is_unordered(nan, nan));
}
```
