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
This function is similar to `nextafter`, but the direction parameter `to` is always a double. This only makes a difference for the float version, when `to` is so close to `from` that converting it to a float would make them equal. For doubles the two functions are the same.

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
	alert("nexttoward", "Gap after 1.0f: " + (next - x) + "\nGap before 1.0f: " + (x - prev)); // These are FLOAT_EPSILON and FLOAT_NEG_EPSILON
}
```
