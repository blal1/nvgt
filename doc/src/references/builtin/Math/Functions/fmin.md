# fmin
Returns the smaller of two floating-point values (single-precision).

```NVGT
float fmin(float a, float b);
```

## Arguments
* float a: the first value.
* float b: the second value.

## Returns
float: the smaller of a and b.

## Remarks
This is the single-precision minimum function. For double precision, use `dmin`.

If one argument is NaN and the other is a valid number, `fmin` returns the valid number. This is useful when you want to ignore NaN values.

Special cases:
* fmin(x, NaN) = x
* fmin(NaN, x) = x
* fmin(NaN, NaN) = NaN

This differs from choosing with a comparison such as `a < b ? a : b`, whose result with NaN depends on the order of the arguments.

## Example
```NVGT
void main() {
	float a = 3.5f;
	float b = 2.1f;
	alert("fmin", "fmin(3.5, 2.1) = " + fmin(a, b)); // 2.1
	// NaN handling
	float nan_val = sqrtf(-1.0f); // NaN
	alert("fmin with NaN", "fmin(5, NaN) = " + fmin(5.0f, nan_val)); // 5.0
}
```
