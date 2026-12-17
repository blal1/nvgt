# is_greater_equal
Compares two floating-point values, returning true if the first is greater than or equal to the second.

```NVGT
bool is_greater_equal(float x, float y);
bool is_greater_equal(double x, double y);
```

## Arguments
* float/double x: the first value.
* float/double y: the second value.

## Returns
bool: true if x >= y, false otherwise (including when either is NaN).

## Remarks
This function performs a comparison that is guaranteed not to raise a floating-point exception when either argument is NaN. With regular comparison operators, comparing with NaN may raise an "invalid" floating-point exception on some systems.

If either argument is NaN, the function returns false (since NaN is unordered with respect to all values).

This function is equivalent to `x >= y` when neither value is NaN.

## Example
```NVGT
void main() {
	double a = 5.0, b = 5.0, c = 3.0;
	double nan = 0.0 / 0.0;
	alert("is_greater_equal", "is_greater_equal(5, 5) = " + is_greater_equal(a, b) +
		"\nis_greater_equal(5, 3) = " + is_greater_equal(a, c) +
		"\nis_greater_equal(5, NaN) = " + is_greater_equal(a, nan));
}
```
