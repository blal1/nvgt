# dmin
Returns the smaller of two double-precision floating-point values.

```NVGT
double dmin(double a, double b);
```

## Arguments
* double a: the first value.
* double b: the second value.

## Returns
double: the smaller of a and b.

## Remarks
This is the double-precision minimum function. For single precision, use `fmin`.

If one argument is NaN and the other is a valid number, `dmin` returns the valid number. This is useful when you want to ignore NaN values.

Special cases:
* dmin(x, NaN) = x
* dmin(NaN, x) = x
* dmin(NaN, NaN) = NaN

This differs from choosing with a comparison such as `a > b ? a : b`, whose result with NaN depends on the order of the arguments.

## Example
```NVGT
void main() {
	double a = 3.5;
	double b = 2.1;
	alert("dmin", "dmin(3.5, 2.1) = " + dmin(a, b)); // 2.1
}
```
