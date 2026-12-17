# is_nan
Checks if a floating-point value is NaN (Not a Number).

```NVGT
bool is_nan(float x);
bool is_nan(double x);
```

## Arguments
* float/double x: the value to check.

## Returns
bool: true if x is NaN, false otherwise.

## Remarks
NaN (Not a Number) results from undefined operations like 0/0, infinity - infinity, or sqrt(-1). NaN has the special property that it is not equal to anything, including itself.

Because NaN != NaN, you cannot check for NaN using `x != x` reliably in all cases (though it often works). Using `is_nan` is the recommended way to check for NaN values.

NaN can propagate through calculations: any arithmetic operation involving NaN produces NaN.

## Example
```NVGT
void main() {
	double a = 0.0 / 0.0;  // NaN
	double b = sqrt(-1.0); // NaN
	double c = 1.5;
	alert("is_nan", "is_nan(0/0) = " + is_nan(a) +
		"\nis_nan(sqrt(-1)) = " + is_nan(b) +
		"\nis_nan(1.5) = " + is_nan(c));
	// NaN is not equal to itself
	alert("NaN comparison", "NaN == NaN: " + (a == a)); // false
}
```
