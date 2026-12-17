# calculate_lgamma
Computes the natural logarithm of the absolute value of the gamma function.

```NVGT
float calculate_lgamma(float x);
double calculate_lgamma(double x);
```

## Arguments
* float/double x: the input value.

## Returns
float/double: ln(|Gamma(x)|).

## Remarks
The log-gamma function computes ln(|Gamma(x)|), which avoids the overflow that would occur when computing Gamma(x) directly for large x.

Since the gamma function grows extremely rapidly (faster than exponential), using `calculate_lgamma` is essential when working with large factorials or gamma values. For example, Gamma(171) overflows a double, but lgamma(171) is perfectly representable.

Properties:
* lgamma(1) = 0
* lgamma(2) = 0
* lgamma(x) is positive for x > 2 and for 0 < x < 1
* lgamma(NaN) = NaN

This function is essential in statistical calculations, particularly for binomial coefficients and probability distributions.

## Example
```NVGT
void main() {
	// Computing large factorials
	// 100! would overflow, but log(100!) is fine
	double log_factorial_100 = calculate_lgamma(101.0);
	alert("log(100!)", "ln(100!) = " + log_factorial_100); // about 363.74
	// Binomial coefficient C(100, 50) = 100! / (50! * 50!)
	double log_binom = calculate_lgamma(101.0) - 2 * calculate_lgamma(51.0);
	double binom = exp(log_binom);
	alert("C(100,50)", "C(100,50) = " + binom); // about 1.009e29
}
```
