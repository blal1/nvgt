# dmax
Returns the larger of two double-precision floating-point values.

```NVGT
double dmax(double a, double b);
```

## Arguments
* double a: the first value.
* double b: the second value.

## Returns
double: the larger of a and b.

## Remarks
This is the double-precision maximum function. For single precision, use `fmax`.

If one argument is NaN and the other is a valid number, `dmax` returns the valid number. This is useful when you want to ignore NaN values.

Special cases:
* dmax(x, NaN) = x
* dmax(NaN, x) = x
* dmax(NaN, NaN) = NaN

This differs from choosing with a comparison such as `a > b ? a : b`, whose result with NaN depends on the order of the arguments.

## Example
```NVGT
void main() {
	double a = 3.5;
	double b = 2.1;
	alert("dmax", "dmax(3.5, 2.1) = " + dmax(a, b)); // 3.5
}
```
