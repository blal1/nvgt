# is_negative
Checks if the sign bit of a floating-point value is set (negative).

```NVGT
bool is_negative(float x);
bool is_negative(double x);
```

## Arguments
* float/double x: the value to check.

## Returns
bool: true if x has its sign bit set, false otherwise.

## Remarks
This function checks the sign bit directly, which means:
* Negative numbers return true
* Positive numbers return false
* Negative zero (-0.0) returns true
* Positive zero (+0.0) returns false
* Negative infinity returns true
* Negative NaN returns true (NaN can have a sign bit)

This differs from checking `x < 0`, which returns false for negative zero and is undefined for NaN.

## Example
```NVGT
void main() {
	double pos = 5.0;
	double neg = -5.0;
	double pos_zero = 0.0;
	double neg_zero = -0.0;
	alert("is_negative", "is_negative(5) = " + is_negative(pos) +
		"\nis_negative(-5) = " + is_negative(neg) +
		"\nis_negative(0.0) = " + is_negative(pos_zero) +
		"\nis_negative(-0.0) = " + is_negative(neg_zero));
}
```
