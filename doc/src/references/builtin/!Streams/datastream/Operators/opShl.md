# opShl
Write a value with the `<<` operator.

`datastream& opShl(T value);`

## Arguments:
* T value: the value to write. T can be int8, uint8, int16, uint16, int, uint, int64, uint64, float, double or string.

## Returns:
datastream&: the stream itself, so that several values can be written in the same statement.

## Remarks:
This does the same thing as the write function for that type, such as write_int for an int and write_string for a string. The type of the expression decides how many bytes are written, so convert the value if you want another type: `ds << uint8(5)` writes 1 byte while `ds << 5` writes 4.

There is no version for bool. Write `uint8(value ? 1 : 0)` instead.

## Example:
```NVGT
void main() {
	datastream ds;
	ds << "Alex" << 75 << uint8(1);
	alert("example", ds.str().length()); // Displays 10: 5 bytes for the string and its length, 4 for the int and 1 for the uint8.
}
```
