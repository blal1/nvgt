# absf
Returns the absolute value of a floating-point number (single-precision version).

```NVGT
float absf(float v);
```

## Arguments
* float v: the value whose absolute value is to be calculated.

## Returns
float: the absolute value (magnitude) of the input, which is always non-negative.

## Remarks
This is the single-precision (float) version of the absolute value function. For double precision, use `abs`.

The absolute value of a number is its distance from zero on the number line, regardless of direction.

Special cases:
* absf(0) = 0
* absf(-0) = 0
* absf(infinity) = infinity
* absf(-infinity) = infinity
* absf(NaN) = NaN

## Example
```NVGT
void main() {
	float value = -3.14f;
	alert("absf", "absf(-3.14) = " + absf(value)); // 3.14
}
```
