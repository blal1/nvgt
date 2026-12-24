# fpclassify
Classifies a floating-point value into one of several categories.

```NVGT
int fpclassify(float x);
int fpclassify(double x);
```

## Arguments
* float/double x: the value to classify.

## Returns
int: one of the floating_point_classification enum values: FP_NORMAL, FP_SUBNORMAL, FP_ZERO, FP_INFINITE, or FP_NAN.

## Remarks
This function categorizes a floating-point number into one of five categories:
* FP_NORMAL: a normal (normalized) floating-point number
* FP_SUBNORMAL: a subnormal (denormalized) number, very small and with reduced precision
* FP_ZERO: positive or negative zero
* FP_INFINITE: positive or negative infinity
* FP_NAN: Not a Number

This is useful for checking the validity of computation results before using them in further calculations.

For checking specific conditions, you can also use the more specific functions: `is_finite`, `is_inf`, `is_nan`, `is_normal`.

## Example
```NVGT
void main() {
	double[] values = {1.5, 0.0, -log(0.0), sqrt(-1.0), 1e-320};
	string[] names = {"1.5", "0.0", "-log(0)", "sqrt(-1)", "1e-320"};
	string result = "";
	for (uint i = 0; i < values.length(); i++) {
		int c = fpclassify(values[i]);
		string cname;
		if (c == FP_NORMAL) cname = "normal";
		else if (c == FP_SUBNORMAL) cname = "subnormal";
		else if (c == FP_ZERO) cname = "zero";
		else if (c == FP_INFINITE) cname = "infinite";
		else if (c == FP_NAN) cname = "NaN";
		result += names[i] + " -> " + cname + "\n";
	}
	alert("fpclassify", result);
}
```
