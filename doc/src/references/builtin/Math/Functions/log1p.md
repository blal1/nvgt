# log1p
Returns the natural logarithm of (1 + x), computed accurately even when x is close to zero.

```NVGT
float log1p(float a);
double log1p(double a);
```

## Arguments
* float/double a: the value to add to 1 before taking the logarithm. Must be greater than -1.

## Returns
float/double: ln(1 + a).

## Remarks
When x is very small, computing `log(1 + x)` directly loses precision because 1 + x is very close to 1. The `log1p` function avoids this problem by using a specialized algorithm.

This function is commonly used in statistics (especially with log-probabilities), financial calculations, and anywhere log(1 + x) appears with potentially small x values.

Special cases:
* log1p(0) = 0
* log1p(-1) = -infinity
* log1p(x) = NaN if x < -1
* log1p(infinity) = infinity
* log1p(NaN) = NaN

The inverse function is `expm1`, which computes e^x - 1 accurately for small x.

## Example
```NVGT
void main() {
	double small = 1e-15;
	double naive = log(1 + small); // about 1.11e-15, 11 percent off
	double accurate = log1p(small); // 1e-15
	alert("Comparison", "log(1+x) = " + naive + "\nlog1p(x) = " + accurate);
}
```
