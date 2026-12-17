# exp2
Returns 2 raised to the given power.

```NVGT
float exp2(float a);
double exp2(double a);
```

## Arguments
* float/double a: the exponent value.

## Returns
float/double: 2^a.

## Remarks
This function computes 2^a more accurately than using `pow(2, a)`, especially for integer exponents.

The function is useful for working with binary scales, power-of-two calculations, and in areas like signal processing and computer graphics.

Special cases:
* exp2(0) = 1
* exp2(1) = 2
* exp2(10) = 1024
* exp2(-1) = 0.5
* exp2(-infinity) = 0
* exp2(infinity) = infinity
* exp2(NaN) = NaN

## Example
```NVGT
void main() {
	double value = exp2(10);
	alert("exp2", "2^10 = " + value); // 1024
}
```
