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
The difference with the `>` operator is what happens with NaN. In NVGT scripts, `x > y` is true if either value is NaN, which is not what the IEEE 754 standard prescribes or what most other languages do. Use this function when one of the values could be NaN.

If either argument is NaN, the function returns false (since NaN is unordered with respect to all values).

This function is equivalent to `x > y` when neither value is NaN.

## Example
```NVGT
void main() {
	double a = 5.0, b = 3.0;
	double nan = sqrt(-1.0); // NaN
	alert("is_greater", "is_greater(5, 3) = " + is_greater(a, b) +
		"\nis_greater(3, 5) = " + is_greater(b, a) +
		"\nis_greater(5, NaN) = " + is_greater(a, nan));
}
```
