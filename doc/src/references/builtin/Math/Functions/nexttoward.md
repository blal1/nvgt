# nexttoward
Returns the next representable floating-point value in the direction of a double value.

```NVGT
float nexttoward(float from, double to);
double nexttoward(double from, double to);
```

## Arguments
* float/double from: the starting value.
* double to: the direction value (always double precision for maximum precision).

## Returns
float/double: the next representable value after from in the direction of to.

## Remarks
This function is similar to `nextafter`, but the direction parameter `to` is always a double (long double in C++), providing higher precision for the direction comparison.

For floats, this means the direction is determined using double-precision comparison, which can matter when `from` is exactly representable as a double but `to` is between representable float values.

Special cases:
* nexttoward(x, x) = x (using double comparison)
* nexttoward(0, positive) = smallest positive subnormal
* nexttoward(0, negative) = smallest negative subnormal
* nexttoward(NaN, y) = NaN
* nexttoward(x, NaN) = NaN

## Example
```NVGT
void main() {
	float x = 1.0f;
	float next = nexttoward(x, 2.0);
	float prev = nexttoward(x, 0.0);
	alert("nexttoward", "After 1.0f: " + next + "\nBefore 1.0f: " + prev);
}
```
