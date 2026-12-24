# copysign
Returns a value with the magnitude of one argument and the sign of another.

```NVGT
float copysign(float mag, float sgn);
double copysign(double mag, double sgn);
```

## Arguments
* float/double mag: the value that provides the magnitude.
* float/double sgn: the value that provides the sign.

## Returns
float/double: a value with the magnitude of mag and the sign of sgn.

## Remarks
This function combines the absolute value of `mag` with the sign bit of `sgn`. It is useful for:
* Transferring signs between values
* Implementing sign-aware algorithms
* Working with negative zero

The function works correctly with special values:
* copysign(x, -0.0) gives -|x| (negative zero has a negative sign)
* copysign(NaN, negative) = -NaN
* copysign(infinity, negative) = -infinity

## Example
```NVGT
void main() {
	double a = copysign(5.0, -1.0);  // -5.0
	double b = copysign(-5.0, 1.0);  // 5.0
	double c = copysign(5.0, -0.0);  // -5.0 (negative zero has negative sign)
	alert("copysign", "copysign(5, -1) = " + a + "\ncopysign(-5, 1) = " + b + "\ncopysign(5, -0.0) = " + c);
}
```
