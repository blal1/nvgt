# calculate_gamma
Computes the gamma function of a value.

```NVGT
float calculate_gamma(float x);
double calculate_gamma(double x);
```

## Arguments
* float/double x: the input value.

## Returns
float/double: the gamma function of x.

## Remarks
The gamma function extends the factorial to numbers that are not whole. For positive integers, Gamma(n) = (n-1)!

The gamma function is defined for all real numbers except non-positive integers (0, -1, -2, ...), where it has poles.

Properties:
* Gamma(1) = 1
* Gamma(n) = (n-1)! for positive integers
* Gamma(x+1) = x * Gamma(x)
* Gamma(0.5) = sqrt(pi)
* Gamma(0) = infinity
* Gamma(x) = NaN for negative integers
* Gamma(x) = infinity if the result is too large to be represented, which for a double happens from about x = 171.7
* Gamma(NaN) = NaN

The gamma function is important in statistics (appears in the chi-squared and t-distributions), physics, and combinatorics.

For the natural logarithm of the gamma function, use `calculate_lgamma`, which avoids overflow for large arguments.

## Example
```NVGT
void main() {
	// Gamma(5) = 4! = 24
	double result = calculate_gamma(5.0);
	alert("Gamma(5)", "Gamma(5) = " + result); // 24.0
	// Gamma(0.5) = sqrt(pi)
	double half = calculate_gamma(0.5);
	alert("Gamma(0.5)", "Gamma(0.5) = " + half); // approximately 1.7725
}
```
