# ceilf
Returns the smallest integer value not less than the given value (single-precision version).

```NVGT
float ceilf(float x);
```

## Arguments
* float x: the value to round up.

## Returns
float: the ceiling of x (smallest integer >= x), as a floating-point number.

## Remarks
This is the single-precision (float) version of the ceiling function. For double precision, use `ceil`.

The ceiling function rounds toward positive infinity. It is the opposite of `floorf`, which rounds toward negative infinity.

Special cases:
* ceilf(integer) = that integer
* ceilf(2.3) = 3
* ceilf(-2.3) = -2
* ceilf(infinity) = infinity
* ceilf(-infinity) = -infinity
* ceilf(NaN) = NaN

## Example
```NVGT
void main() {
	float a = ceilf(2.3f);  // 3.0
	float b = ceilf(-2.3f); // -2.0
	alert("ceilf", "ceilf(2.3) = " + a + "\nceilf(-2.3) = " + b);
}
```
