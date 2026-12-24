# is_nan
Checks if a floating-point value is NaN (Not a Number).

```NVGT
bool is_nan(float x);
bool is_nan(double x);
```

## Arguments
* float/double x: the value to check.

## Returns
bool: true if x is NaN, false otherwise.

## Remarks
NaN (Not a Number) results from undefined operations like infinity - infinity, sqrt(-1) or acos(2). Dividing zero by zero with the `/` operator throws a "Divide by zero" exception in a script rather than giving NaN. NaN has the special property that it is not equal to anything, including itself.

This means that `x == NaN` can't be used to find out if a value is NaN, so use `is_nan` instead. The comparison operators can also surprise: in a script, `x > y` and `x >= y` are true if either value is NaN.

NaN can propagate through calculations: any arithmetic operation involving NaN produces NaN.

## Example
```NVGT
void main() {
	double a = acos(2.0); // NaN
	double b = sqrt(-1.0); // NaN
	double c = 1.5;
	alert("is_nan", "is_nan(acos(2)) = " + is_nan(a) +
		"\nis_nan(sqrt(-1)) = " + is_nan(b) +
		"\nis_nan(1.5) = " + is_nan(c));
	// NaN is not equal to itself
	alert("NaN comparison", "NaN == NaN: " + (a == a ? "true" : "false")); // false
}
```
