# is_finite
Checks if a floating-point value is finite (not infinite and not NaN).

```NVGT
bool is_finite(float x);
bool is_finite(double x);
```

## Arguments
* float/double x: the value to check.

## Returns
bool: true if x is a finite number, false if x is infinite or NaN.

## Remarks
A finite number is any floating-point value that is not positive infinity, negative infinity, or NaN. This includes normal numbers, subnormal numbers, and zero.

This function is useful for validating computation results before using them, as many calculations can produce infinity or NaN when input values are extreme or invalid.

This is equivalent to checking `!is_inf(x) && !is_nan(x)`.

## Example
```NVGT
void main() {
	double a = 1.5;
	double b = -log(0.0); // infinity
	double c = sqrt(-1.0); // NaN
	alert("is_finite", "is_finite(1.5) = " + is_finite(a) + 
		"\nis_finite(-log(0)) = " + is_finite(b) +
		"\nis_finite(sqrt(-1)) = " + is_finite(c));
}
```
