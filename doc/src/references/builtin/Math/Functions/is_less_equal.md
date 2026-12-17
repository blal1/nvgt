# is_less_equal
Compares two floating-point values, returning true if the first is less than or equal to the second.

```NVGT
bool is_less_equal(float x, float y);
bool is_less_equal(double x, double y);
```

## Arguments
* float/double x: the first value.
* float/double y: the second value.

## Returns
bool: true if x <= y, false otherwise (including when either is NaN).

## Remarks
This function performs a comparison that is guaranteed not to raise a floating-point exception when either argument is NaN. With regular comparison operators, comparing with NaN may raise an "invalid" floating-point exception on some systems.

If either argument is NaN, the function returns false (since NaN is unordered with respect to all values).

This function is equivalent to `x <= y` when neither value is NaN.

## Example
```NVGT
void main() {
	double a = 5.0, b = 5.0, c = 7.0;
	double nan = 0.0 / 0.0;
	alert("is_less_equal", "is_less_equal(5, 5) = " + is_less_equal(a, b) +
		"\nis_less_equal(5, 7) = " + is_less_equal(a, c) +
		"\nis_less_equal(5, NaN) = " + is_less_equal(a, nan));
}
```
