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
The difference with the `>=` operator is what happens with NaN. In NVGT scripts, `x >= y` is true if either value is NaN, which is not what the IEEE 754 standard prescribes or what most other languages do. Use this function when one of the values could be NaN.

If either argument is NaN, the function returns false (since NaN is unordered with respect to all values).

This function is equivalent to `x >= y` when neither value is NaN.

## Example
```NVGT
void main() {
	double a = 5.0, b = 5.0, c = 3.0;
	double nan = sqrt(-1.0); // NaN
	alert("is_greater_equal", "is_greater_equal(5, 5) = " + is_greater_equal(a, b) +
		"\nis_greater_equal(5, 3) = " + is_greater_equal(a, c) +
		"\nis_greater_equal(5, NaN) = " + is_greater_equal(a, nan));
}
```
