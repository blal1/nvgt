# is_greater
Compares two floating-point values, returning true if the first is greater than the second.

```NVGT
bool is_greater(float x, float y);
bool is_greater(double x, double y);
```

## Arguments
* float/double x: the first value.
* float/double y: the second value.

## Returns
bool: true if x > y, false otherwise (including when either is NaN).

## Remarks
This function performs a comparison that is guaranteed not to raise a floating-point exception when either argument is NaN. With regular comparison operators, comparing with NaN may raise an "invalid" floating-point exception on some systems.

If either argument is NaN, the function returns false (since NaN is unordered with respect to all values).

This function is equivalent to `x > y` when neither value is NaN.

## Example
```NVGT
void main() {
	double a = 5.0, b = 3.0;
	double nan = 0.0 / 0.0;
	alert("is_greater", "is_greater(5, 3) = " + is_greater(a, b) +
		"\nis_greater(3, 5) = " + is_greater(b, a) +
		"\nis_greater(5, NaN) = " + is_greater(a, nan));
}
```
