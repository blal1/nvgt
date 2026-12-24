# seek_end
Move to the end of the stream.

`bool seek_end(uint64 offset = 0);`

## Arguments:
* uint64 offset = 0: a number of bytes to add to the position of the end. Leave it at 0.

## Returns:
bool: true if the stream could be moved, false otherwise.

## Remarks:
The offset goes forward, not back: `seek_end(3)` tries to go 3 bytes past the end, which fails on a plain datastream. To go to a position shortly before the end, call `seek_end()`, then `seek_relative()` with a negative number.

This is how you add data to a stream that was created with some contents, since such a stream starts at its beginning.

## Example:
```NVGT
void main() {
	datastream ds("sword,shield");
	ds.seek_end();
	ds.write(",lantern");
	alert("example", ds.str()); // Displays "sword,shield,lantern".
	ds.seek_end();
	ds.seek_relative(-7);
	alert("example", ds.read()); // Displays "lantern".
}
```
