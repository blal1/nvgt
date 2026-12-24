# fmax
Returns the larger of two floating-point values (single-precision).

```NVGT
float fmax(float a, float b);
```

## Arguments
* float a: the first value.
* float b: the second value.

## Returns
float: the larger of a and b.

## Remarks
This is the single-precision maximum function. For double precision, use `dmax`.

If one argument is NaN and the other is a valid number, `fmax` returns the valid number. This is useful when you want to ignore NaN values.

Special cases:
* fmax(x, NaN) = x
* fmax(NaN, x) = x
* fmax(NaN, NaN) = NaN

This differs from choosing with a comparison such as `a > b ? a : b`, whose result with NaN depends on the order of the arguments.

## Example
```NVGT
void main() {
	float a = 3.5f;
	float b = 2.1f;
	alert("fmax", "fmax(3.5, 2.1) = " + fmax(a, b)); // 3.5
	// NaN handling
	float nan_val = sqrtf(-1.0f); // NaN
	alert("fmax with NaN", "fmax(5, NaN) = " + fmax(5.0f, nan_val)); // 5.0
}
```
