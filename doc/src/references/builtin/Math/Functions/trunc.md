# trunc
Rounds a floating-point value toward zero to the nearest integer.

```NVGT
float trunc(float x);
double trunc(double x);
```

## Arguments
* float/double x: the value to truncate.

## Returns
float/double: the value with its fractional part removed, rounding toward zero.

## Remarks
The truncation function rounds toward zero, which means it rounds positive values down and negative values up. This is different from `floor` (always rounds down) and `ceil` (always rounds up).

Truncation is equivalent to discarding the fractional part of a number, which is the same as casting to an integer and back (except that trunc handles special values and very large numbers correctly).

Special cases:
* trunc(integer) = that integer
* trunc(2.9) = 2
* trunc(-2.9) = -2
* trunc(infinity) = infinity
* trunc(-infinity) = -infinity
* trunc(NaN) = NaN

## Example
```NVGT
void main() {
	double a = trunc(2.9);  // 2.0
	double b = trunc(-2.9); // -2.0
	alert("trunc", "trunc(2.9) = " + a + "\ntrunc(-2.9) = " + b);
}
```
