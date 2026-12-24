# nextafter
Returns the next representable floating-point value in the direction of another value.

```NVGT
float nextafter(float from, float to);
double nextafter(double from, double to);
```

## Arguments
* float/double from: the starting value.
* float/double to: the direction value.

## Returns
float/double: the next representable value after from in the direction of to.

## Remarks
This function returns the floating-point value adjacent to `from` in the direction of `to`. If `from` equals `to`, it returns `to`.

This is useful for:
* Iterating through all representable floating-point values in a range
* Finding the smallest increment for a given floating-point value
* Implementing robust numerical comparisons

Special cases:
* nextafter(x, x) = x
* nextafter(0, positive) = smallest positive subnormal
* nextafter(0, negative) = smallest negative subnormal
* nextafter(NaN, y) = NaN
* nextafter(x, NaN) = NaN

## Example
```NVGT
void main() {
	double x = 1.0;
	double next = nextafter(x, 2.0);
	double prev = nextafter(x, 0.0);
	// Converting these to a string would just give 1, because they are too close to it. Show the differences instead.
	alert("nextafter", "Gap after 1.0: " + (next - x) + "\nGap before 1.0: " + (x - prev)); // These are DOUBLE_EPSILON and DOUBLE_NEG_EPSILON
}
```
