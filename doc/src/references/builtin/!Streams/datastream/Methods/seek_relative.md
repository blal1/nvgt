# seek_relative
Move forward or back from the current position.

`bool seek_relative(int64 offset);`

## Arguments:
* int64 offset: the number of bytes to move by. A negative number goes back.

## Returns:
bool: true if the stream could be moved, false otherwise.

## Remarks:
In a stream that can both be read and written, each of the two positions is moved by this amount from where it was.

This is handy to skip data that you don't need when you read a binary file. As with seek, a move that fails, for example before the beginning, sets the fail property to true until you seek again.

## Example:
```NVGT
void main() {
	datastream ds;
	ds << 1 << 2 << 3; // Three integers of 4 bytes each.
	ds.seek(0);
	ds.seek_relative(4); // Skip the first one.
	alert("example", ds.read_int()); // Displays 2.
	ds.seek_relative(-4); // Go back to read the same one again.
	alert("example", ds.read_int()); // Displays 2 again.
}
```
