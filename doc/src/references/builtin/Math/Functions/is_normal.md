# is_normal
Checks if a floating-point value is a normal (normalized) number.

```NVGT
bool is_normal(float x);
bool is_normal(double x);
```

## Arguments
* float/double x: the value to check.

## Returns
bool: true if x is a normal floating-point number, false if it is zero, subnormal, infinite, or NaN.

## Remarks
A normal floating-point number is one that:
* Is not zero
* Is not subnormal (very small numbers with reduced precision)
* Is not infinite
* Is not NaN

Normal numbers have full precision according to the floating-point format. Subnormal numbers sacrifice precision to represent values smaller than the minimum normal value.

This function is useful when you need to ensure full floating-point precision for calculations.

## Example
```NVGT
void main() {
	double normal = 1.5;
	double zero = 0.0;
	double subnormal = 1e-320; // Very small, subnormal for double
	double inf = -log(0.0); // infinity
	alert("is_normal", "is_normal(1.5) = " + is_normal(normal) +
		"\nis_normal(0) = " + is_normal(zero) +
		"\nis_normal(1e-320) = " + is_normal(subnormal) +
		"\nis_normal(inf) = " + is_normal(inf));
}
```
