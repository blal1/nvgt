# is_less
Compares two floating-point values, returning true if the first is less than the second.

```NVGT
bool is_less(float x, float y);
bool is_less(double x, double y);
```

## Arguments
* float/double x: the first value.
* float/double y: the second value.

## Returns
bool: true if x < y, false otherwise (including when either is NaN).

## Remarks
This function performs a comparison that is guaranteed not to raise a floating-point exception when either argument is NaN. With regular comparison operators, comparing with NaN may raise an "invalid" floating-point exception on some systems.

If either argument is NaN, the function returns false (since NaN is unordered with respect to all values).

This function is equivalent to `x < y` when neither value is NaN.

## Example
```NVGT
void main() {
	double a = 3.0, b = 5.0;
	double nan = 0.0 / 0.0;
	alert("is_less", "is_less(3, 5) = " + is_less(a, b) +
		"\nis_less(5, 3) = " + is_less(b, a) +
		"\nis_less(3, NaN) = " + is_less(a, nan));
}
```
