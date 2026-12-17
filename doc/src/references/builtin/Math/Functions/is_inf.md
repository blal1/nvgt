# is_inf
Checks if a floating-point value is positive or negative infinity.

```NVGT
bool is_inf(float x);
bool is_inf(double x);
```

## Arguments
* float/double x: the value to check.

## Returns
bool: true if x is positive or negative infinity, false otherwise.

## Remarks
Infinity can result from operations like division by zero or from overflow. Both positive infinity (+inf) and negative infinity (-inf) cause this function to return true.

Checking for infinity is important before using computation results, as infinities can propagate through subsequent calculations in unexpected ways.

## Example
```NVGT
void main() {
	double a = 1.0 / 0.0;  // positive infinity
	double b = -1.0 / 0.0; // negative infinity
	double c = 1.5;
	alert("is_inf", "is_inf(1/0) = " + is_inf(a) +
		"\nis_inf(-1/0) = " + is_inf(b) +
		"\nis_inf(1.5) = " + is_inf(c));
}
```
