# is_less_greater
Checks if two floating-point values are less than or greater than each other (not equal and not unordered).

```NVGT
bool is_less_greater(float x, float y);
bool is_less_greater(double x, double y);
```

## Arguments
* float/double x: the first value.
* float/double y: the second value.

## Returns
bool: true if x < y or x > y, false if x == y or if either is NaN.

## Remarks
This function returns true if the two values are ordered and not equal. It is equivalent to `(x < y) || (x > y)` but is guaranteed not to raise a floating-point exception when either argument is NaN.

The function returns false in two cases:
* When x equals y (they are ordered and equal)
* When either value is NaN (they are unordered)

This is different from `x != y`, which returns true when comparing with NaN (since NaN != NaN).

## Example
```NVGT
void main() {
	double a = 5.0, b = 3.0, c = 5.0;
	double nan = 0.0 / 0.0;
	alert("is_less_greater", "is_less_greater(5, 3) = " + is_less_greater(a, b) +
		"\nis_less_greater(5, 5) = " + is_less_greater(a, c) +
		"\nis_less_greater(5, NaN) = " + is_less_greater(a, nan));
}
```
