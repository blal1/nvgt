# wseek
Move only the write position of a stream.

1. `bool wseek(uint64 offset);`
2. `bool wseek_end(uint64 offset = 0);`
3. `bool wseek_relative(int64 offset);`

## Arguments (1):
* uint64 offset: the position to move to, in bytes from the beginning of the stream.

## Arguments (2):
* uint64 offset = 0: a number of bytes to add to the position of the end. A negative number goes back from there.

## Arguments (3):
* int64 offset: the number of bytes to move by. A negative number goes back.

## Returns:
bool: true if the position could be changed, false otherwise, including when the stream can't be written to.

## Remarks:
These functions do the same thing as seek, seek_end and seek_relative, but they leave the read position alone. The difference only matters for plain datastreams, which have two separate positions. The current write position is in the wpos property.

A file opened for both reading and writing has a single position in the file on disk, so call seek between reading and writing there instead.

## Example:
```NVGT
void main() {
	datastream ds("score: 000");
	ds.sync_rw_cursors = false; // Don't let write() move the read position.
	ds.wseek(7);
	ds.write("250");
	alert("example", ds.read()); // Displays "score: 250", since the read position is still at the beginning.
}
```
