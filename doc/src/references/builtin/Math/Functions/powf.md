# powf
Raises a base to a power (single-precision version).

```NVGT
float powf(float a, float b);
```

## Arguments
* float a: the base value.
* float b: the exponent value.

## Returns
float: a^b (a raised to the power b).

## Remarks
This is the single-precision (float) version of the power function. For double precision, use `pow`.

Special cases:
* powf(x, 0) = 1 for any x, including 0
* powf(0, y) = 0 for positive y
* powf(1, y) = 1 for any y
* powf(x, 1) = x
* powf(negative, non-integer) = NaN

For computing 2^x specifically, you can use `exp2`. For computing e^x, use `exp`.

## Example
```NVGT
void main() {
	float base = 2.0f;
	float exponent = 8.0f;
	alert("powf", "2^8 = " + powf(base, exponent)); // 256
}
```
