# count_leading_zeroes
Counts the number of consecutive zero bits starting from the most significant bit.

```NVGT
int count_leading_zeroes(uint8 x);
int count_leading_zeroes(uint16 x);
int count_leading_zeroes(uint32 x);
int count_leading_zeroes(uint64 x);
```

## Arguments
* uint8/uint16/uint32/uint64 x: the unsigned integer value.

## Returns
int: the number of consecutive zero bits starting from the most significant bit.

## Remarks
This function counts how many zero bits appear before the first one bit when looking at the binary representation from left to right (most significant to least significant).

For a value of zero, it returns the total number of bits in the type (8, 16, 32, or 64).

Common uses include:
* Finding the position of the highest set bit
* Normalizing numbers in floating-point-like operations
* Implementing fast integer logarithms

Properties:
* count_leading_zeroes(0) = number of bits in the type
* count_leading_zeroes(1) for uint8 = 7 (binary: 00000001)
* count_leading_zeroes(128) for uint8 = 0 (binary: 10000000)

## Example
```NVGT
void main() {
	uint8 a = 1;   // 00000001 -> 7 leading zeroes
	uint8 b = 128; // 10000000 -> 0 leading zeroes
	uint8 c = 15;  // 00001111 -> 4 leading zeroes
	alert("count_leading_zeroes", "clz(1) = " + count_leading_zeroes(a) +
		"\nclz(128) = " + count_leading_zeroes(b) +
		"\nclz(15) = " + count_leading_zeroes(c));
}
```
