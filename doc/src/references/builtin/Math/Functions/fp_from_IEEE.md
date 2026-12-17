# fp_from_IEEE
Converts a 32-bit unsigned integer representing an IEEE 754 single-precision floating-point number to a float value.

```NVGT
float fp_from_IEEE(uint raw);
```

## Arguments
* uint raw: the 32-bit IEEE 754 binary representation of a float.

## Returns
float: the floating-point value represented by the given bits.

## Remarks
This function reinterprets the bits of an unsigned integer as a floating-point number according to the IEEE 754 standard. It is useful for low-level manipulation of floating-point representations, such as implementing special mathematical functions or analyzing the binary structure of floats.

The IEEE 754 single-precision format uses:
* 1 bit for the sign
* 8 bits for the exponent
* 23 bits for the mantissa (fraction)

See also `fp_to_IEEE` for the reverse operation.

## Example
```NVGT
void main() {
	// IEEE 754 representation of 1.0f is 0x3F800000
	float one = fp_from_IEEE(0x3F800000);
	alert("Result", "Value: " + one); // 1.0
}
```
