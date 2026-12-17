# floorf
Returns the largest integer value not greater than the given value (single-precision version).

```NVGT
float floorf(float x);
```

## Arguments
* float x: the value to round down.

## Returns
float: the floor of x (largest integer <= x), as a floating-point number.

## Remarks
This is the single-precision (float) version of the floor function. For double precision, use `floor`.

The floor function rounds toward negative infinity. It is the opposite of `ceilf`, which rounds toward positive infinity.

Special cases:
* floorf(integer) = that integer
* floorf(2.7) = 2
* floorf(-2.7) = -3
* floorf(infinity) = infinity
* floorf(-infinity) = -infinity
* floorf(NaN) = NaN

## Example
```NVGT
void main() {
	float a = floorf(2.7f);  // 2.0
	float b = floorf(-2.7f); // -3.0
	alert("floorf", "floorf(2.7) = " + a + "\nfloorf(-2.7) = " + b);
}
```
