# fpToIEEE
Converts a double value to its 64-bit IEEE 754 binary representation.

```NVGT
uint64 fpToIEEE(double fp);
```

## Arguments
* double fp: the double-precision floating-point value to convert.

## Returns
uint64: the 64-bit IEEE 754 binary representation of the double.

## Remarks
This function reinterprets the bits of a double-precision floating-point number as a 64-bit unsigned integer. It is useful for examining the binary representation of doubles, implementing special mathematical functions, or serializing floating-point data.

The IEEE 754 double-precision format uses:
* 1 bit for the sign
* 11 bits for the exponent
* 52 bits for the mantissa (fraction)

See also `fpFromIEEE` for the reverse operation and `fp_to_IEEE` for the single-precision version.

## Example
```NVGT
void main() {
	uint64 bits = fpToIEEE(1.0);
	alert("IEEE 754", "1.0 as uint64: " + bits); // 4607182418800017408 (0x3FF0000000000000)
}
```
