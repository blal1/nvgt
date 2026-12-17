# log2
Returns the base-2 logarithm of a value.

```NVGT
float log2(float a);
double log2(double a);
```

## Arguments
* float/double a: the value whose base-2 logarithm is to be calculated. Must be positive.

## Returns
float/double: the base-2 logarithm of the value.

## Remarks
The base-2 logarithm answers the question: "To what power must 2 be raised to get this value?"

This function is commonly used in computer science for analyzing algorithms, working with binary data, and in signal processing.

Special cases:
* log2(1) = 0
* log2(2) = 1
* log2(1024) = 10
* log2(0) = -infinity
* log2(x) = NaN if x < 0
* log2(infinity) = infinity
* log2(NaN) = NaN

## Example
```NVGT
void main() {
	double value = 1024;
	alert("log2", "log2(1024) = " + log2(value)); // 10
}
```
