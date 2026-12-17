# floating_point_classification
An enumeration of the possible classifications of floating-point numbers, as returned by the `fpclassify` function.

## Values
* FP_NORMAL: indicates a normal (normalized) floating-point number, which is neither zero, subnormal, infinite, nor NaN.
* FP_SUBNORMAL: indicates a subnormal (denormalized) floating-point number. These are very small values near zero that sacrifice precision to represent magnitudes smaller than the minimum normalized value.
* FP_ZERO: indicates a zero value (either positive or negative zero).
* FP_INFINITE: indicates positive or negative infinity, which results from operations like division by zero or overflow.
* FP_NAN: indicates a NaN (Not a Number) value, which results from undefined operations like 0/0 or the square root of a negative number.

## Remarks
These values correspond to the standard C/C++ floating-point classification macros defined in `<cmath>`. The `fpclassify` function returns one of these values for any float or double input.

Understanding the classification of floating-point numbers is important for robust numerical code. For example, you should check for NaN or infinity before using the result of a potentially problematic calculation in further computations.

## Example
```NVGT
void main() {
	double values[] = {1.5, 0.0, 1.0 / 0.0, 0.0 / 0.0, 1e-320};
	string names[] = {"1.5", "0.0", "1.0/0.0", "0.0/0.0", "1e-320"};
	string[] class_names = {"", "FP_NAN", "FP_INFINITE", "", "FP_ZERO", "", "", "", "FP_SUBNORMAL", "", "FP_NORMAL"};
	string result = "";
	for (uint i = 0; i < values.length(); i++) {
		int classification = fpclassify(values[i]);
		string class_name;
		if (classification == FP_NORMAL) class_name = "FP_NORMAL";
		else if (classification == FP_SUBNORMAL) class_name = "FP_SUBNORMAL";
		else if (classification == FP_ZERO) class_name = "FP_ZERO";
		else if (classification == FP_INFINITE) class_name = "FP_INFINITE";
		else if (classification == FP_NAN) class_name = "FP_NAN";
		result += names[i] + " -> " + class_name + "\n";
	}
	alert("Classifications", result);
}
```
