# fpFromIEEE
Converts a 64-bit unsigned integer representing an IEEE 754 double-precision floating-point number to a double value.

```NVGT
double fpFromIEEE(uint64 raw);
```

## Arguments
* uint64 raw: the 64-bit IEEE 754 binary representation of a double.

## Returns
double: the double-precision floating-point value represented by the given bits.

## Remarks
This function reinterprets the bits of a 64-bit unsigned integer as a double-precision floating-point number according to the IEEE 754 standard. It is useful for low-level manipulation of floating-point representations.

The IEEE 754 double-precision format uses:
* 1 bit for the sign
* 11 bits for the exponent
* 52 bits for the mantissa (fraction)

See also `fpToIEEE` for the reverse operation and `fp_from_IEEE` for the single-precision version.

## Example
```NVGT
void main() {
	// IEEE 754 double representation of 1.0 is 0x3FF0000000000000
	double one = fpFromIEEE(0x3FF0000000000000);
	alert("Result", "Value: " + one); // 1.0
}
```
