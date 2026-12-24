# close_to
Determines if two floating-point numbers are close to each other within a specified tolerance.

```NVGT
bool close_to(float a, float b, float epsilon = 0.00001f);
bool close_to(double a, double b, double epsilon = 0.0000000001);
```

## Arguments
* float/double a: the first value to compare.
* float/double b: the second value to compare.
* float/double epsilon = 0.00001f: the tolerance for comparison. Defaults to 0.00001f for floats or 0.0000000001 for doubles.

## Returns
bool: true if the values are considered close to each other, false otherwise.

## Remarks
Due to rounding errors that accumulate over many floating-point operations, it is almost impossible to get exact equality between calculated values. This function provides a way to compare floating-point numbers that accounts for these numerical errors.

The comparison uses relative precision for most values, but falls back to absolute comparison when values are very close to zero. Specifically:
* If a == b (including both being infinity), returns true immediately
* If either value is zero and the absolute difference is less than epsilon, returns true
* Otherwise, returns true if the relative difference is less than epsilon

The relative difference is the difference between the values divided by the sum of their absolute values. This function is therefore made to ignore rounding errors, not to find out whether two things are near each other: for that, compare the distance directly, such as `abs(a - b) < 2`.

## Example
```NVGT
void main() {
	// Summing 0.1 ten times doesn't exactly equal 1.0 due to rounding
	double sum = 0;
	for (int i = 0; i < 10; i++) sum += 0.1;
	alert("Exact comparison", sum == 1.0 ? "equal" : "not equal"); // not equal
	alert("close_to comparison", close_to(sum, 1.0) ? "close" : "not close"); // close
}
```
