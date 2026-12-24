# rseek
Move only the read position of a stream.

1. `bool rseek(uint64 offset);`
2. `bool rseek_end(uint64 offset = 0);`
3. `bool rseek_relative(int64 offset);`

## Arguments (1):
* uint64 offset: the position to move to, in bytes from the beginning of the stream.

## Arguments (2):
* uint64 offset = 0: a number of bytes to add to the position of the end. A negative number goes back from there.

## Arguments (3):
* int64 offset: the number of bytes to move by. A negative number goes back.

## Returns:
bool: true if the position could be changed, false otherwise, including when the stream can't be read from.

## Remarks:
These functions do the same thing as seek, seek_end and seek_relative, but they leave the write position alone. The difference only matters for plain datastreams, which have two separate positions. The current read position is in the rpos property.

A file opened for both reading and writing has a single position in the file on disk, so call seek between reading and writing there instead.

## Example:
```NVGT
void main() {
	datastream ds;
	ds.write("one two");
	ds.rseek(4); // Reading will start here, but writing continues at the end.
	alert("example", ds.read()); // Displays "two".
	ds.write(" three");
	alert("example", ds.str()); // Displays "one two three".
}
```
