# fdim
Computes the positive difference of two floating-point values.

```NVGT
float fdim(float a, float b);
double fdim(double a, double b);
```

## Arguments
* float/double a: the first value.
* float/double b: the second value.

## Returns
float/double: max(a - b, 0). That is, (a - b) if a > b, otherwise 0.

## Remarks
The positive difference function returns a - b only if a is greater than b; otherwise, it returns zero. This is useful for clamping differences to non-negative values.

For example, the damage that gets through armor is `fdim(attack, armor)`: it is never negative, however strong the armor is.

Special cases:
* fdim(x, x) = 0
* fdim(infinity, infinity) = 0
* fdim(NaN, y) = NaN
* fdim(x, NaN) = NaN

## Example
```NVGT
void main() {
	double a = fdim(5.0, 3.0); // 2.0
	double b = fdim(3.0, 5.0); // 0.0
	alert("fdim", "fdim(5, 3) = " + a + "\nfdim(3, 5) = " + b);
}
```
