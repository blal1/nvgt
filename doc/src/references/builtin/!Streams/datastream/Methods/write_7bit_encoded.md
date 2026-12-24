# write_7bit_encoded
Write an integer that takes only as many bytes as its value requires.

`void write_7bit_encoded(uint64 integer);`

## Arguments:
* uint64 integer: the number to write.

## Remarks:
Each byte holds 7 bits of the number, and its highest bit says whether another byte follows. Numbers up to 127 take 1 byte, up to 16383 take 2 bytes, up to 2097151 take 3 bytes, and the biggest ones take 10. This saves space when most of the numbers you store are small, such as lengths and counts. If they are often big, write_int or write_int64 may take less space.

The write_string function stores the length of the string this way.

Negative numbers become very big when converted to uint64, so they take 10 bytes.

## Example:
```NVGT
void main() {
	datastream ds;
	ds.write_7bit_encoded(5);
	alert("example", ds.str().length()); // Displays 1.
	ds.write_7bit_encoded(300);
	alert("example", ds.str().length()); // Displays 3, since 300 took 2 bytes.
}
```
