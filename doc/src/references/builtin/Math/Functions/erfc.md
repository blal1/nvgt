# erfc
Computes the complementary error function of a value.

```NVGT
float erfc(float x);
double erfc(double x);
```

## Arguments
* float/double x: the input value.

## Returns
float/double: the complementary error function of x, which equals 1 - erf(x).

## Remarks
The complementary error function is defined as erfc(x) = 1 - erf(x).

For large values of x, computing 1 - erf(x) directly loses precision because erf(x) is very close to 1. The `erfc` function computes the complementary error function directly without this precision loss.

Properties:
* erfc(0) = 1
* erfc(infinity) = 0
* erfc(-infinity) = 2
* erfc(NaN) = NaN

The complementary error function is useful in probability calculations, particularly for tail probabilities of the normal distribution.

## Example
```NVGT
void main() {
	double result = erfc(1.0);
	alert("erfc", "erfc(1) = " + result); // approximately 0.1573
	// For large x, erfc is more accurate than 1 - erf
	double large = erfc(5.0); // very small positive number
	alert("erfc(5)", "erfc(5) = " + large);
}
```
