# fp_to_IEEE
Converts a float value to its 32-bit IEEE 754 binary representation.

```NVGT
uint fp_to_IEEE(float fp);
```

## Arguments
* float fp: the floating-point value to convert.

## Returns
uint: the 32-bit IEEE 754 binary representation of the float.

## Remarks
This function reinterprets the bits of a floating-point number as an unsigned integer. It is useful for examining the binary representation of floats, implementing special mathematical functions, or serializing floating-point data.

The IEEE 754 single-precision format uses:
* 1 bit for the sign
* 8 bits for the exponent
* 23 bits for the mantissa (fraction)

See also `fp_from_IEEE` for the reverse operation.

## Example
```NVGT
void main() {
	uint bits = fp_to_IEEE(1.0f);
	alert("IEEE 754", "1.0f in hex: 0x" + string_to_upper(hex(bits))); // 0x3F800000
}
```
