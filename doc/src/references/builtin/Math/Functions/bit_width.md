# bit_width
Returns the number of bits needed to represent a value.

```NVGT
int bit_width(uint8 x);
int bit_width(uint16 x);
int bit_width(uint32 x);
int bit_width(uint64 x);
```

## Arguments
* uint8/uint16/uint32/uint64 x: the unsigned integer value.

## Returns
int: the minimum number of bits needed to represent the value x.

## Remarks
The bit width is equivalent to `floor(log2(x)) + 1` for non-zero values, or 0 for zero. It tells you how many bits are needed to store the value.

This is useful for:
* Determining the minimum storage size needed for a value
* Calculating positions in binary data structures
* Implementing variable-length encoding schemes

Properties:
* bit_width(0) = 0
* bit_width(1) = 1
* bit_width(255) = 8
* bit_width(256) = 9

## Example
```NVGT
void main() {
	uint32 values[] = {0, 1, 7, 8, 255, 256};
	string result = "";
	for (uint i = 0; i < values.length(); i++) {
		result += "bit_width(" + values[i] + ") = " + bit_width(values[i]) + "\n";
	}
	alert("bit_width", result);
	// 0->0, 1->1, 7->3, 8->4, 255->8, 256->9
}
```
