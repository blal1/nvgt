# erf
Computes the error function of a value.

```NVGT
float erf(float x);
double erf(double x);
```

## Arguments
* float/double x: the input value.

## Returns
float/double: the error function of x.

## Remarks
The error function (also called the Gauss error function) is defined as:
erf(x) = (2/sqrt(pi)) * integral from 0 to x of exp(-t^2) dt

The error function is important in statistics, probability theory, and physics. It is related to the cumulative distribution function of the normal distribution by:
Phi(x) = 0.5 * (1 + erf(x / sqrt(2)))

Properties:
* erf(0) = 0
* erf(infinity) = 1
* erf(-infinity) = -1
* erf(-x) = -erf(x) (odd function)
* erf(NaN) = NaN

The complementary error function `erfc(x) = 1 - erf(x)` is also available.

## Example
```NVGT
void main() {
	double result = erf(1.0);
	alert("erf", "erf(1) = " + result); // approximately 0.8427
	// Convert to normal CDF
	double x = 1.96; // 97.5th percentile of normal
	double cdf = 0.5 * (1 + erf(x / sqrt(2.0)));
	alert("Normal CDF", "P(Z <= 1.96) = " + cdf); // approximately 0.975
}
```
