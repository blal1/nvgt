# read_7bit_encoded
Read an integer that was written by write_7bit_encoded.

1. `uint64 read_7bit_encoded();`
2. `void read_7bit_encoded(uint64&out integer);`

## Arguments (2):
* uint64&out integer: a variable that receives the number.

## Returns (1):
uint64: the number that was read.

## Remarks:
Both versions read the same thing, only the way you receive the number differs. The write_7bit_encoded function explains the format.

This is always binary, whatever the binary property says.

## Example:
```NVGT
void main() {
	datastream ds;
	ds.write_7bit_encoded(300);
	ds.seek(0);
	alert("example", ds.read_7bit_encoded()); // Displays 300.
}
```
