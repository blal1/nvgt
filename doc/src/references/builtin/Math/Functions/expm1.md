# expm1
Returns e^x - 1, computed in a way that is accurate even when x is close to zero.

```NVGT
float expm1(float a);
double expm1(double a);
```

## Arguments
* float/double a: the exponent value.

## Returns
float/double: e^a - 1.

## Remarks
When x is very small, computing `exp(x) - 1` directly loses precision because exp(x) is very close to 1, and subtracting 1 causes catastrophic cancellation. The `expm1` function avoids this problem by using a specialized algorithm.

This function is commonly used in financial calculations, statistics, and anywhere e^x - 1 appears with potentially small x values.

Special cases:
* expm1(0) = 0
* expm1(-infinity) = -1
* expm1(infinity) = infinity
* expm1(NaN) = NaN

The inverse function is `log1p`, which computes log(1 + x) accurately for small x.

## Example
```NVGT
void main() {
	double small = 1e-15;
	double naive = exp(small) - 1; // about 1.11e-15, 11 percent off
	double accurate = expm1(small); // 1e-15
	alert("Comparison", "exp(x)-1 = " + naive + "\nexpm1(x) = " + accurate);
}
```
