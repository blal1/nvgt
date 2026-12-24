# seek_end
Move to the end of the stream.

`bool seek_end(uint64 offset = 0);`

## Arguments:
* uint64 offset = 0: a number of bytes to add to the position of the end. A negative number goes back from there.

## Returns:
bool: true if the stream could be moved, false otherwise.

## Remarks:
To go to a position shortly before the end, pass a negative number, such as `seek_end(-7)`. A positive number tries to go past the end, which fails on a plain datastream.

This is how you add data to a stream that was created with some contents, since such a stream starts at its beginning.

## Example:
```NVGT
void main() {
	datastream ds("sword,shield");
	ds.seek_end();
	ds.write(",lantern");
	alert("example", ds.str()); // Displays "sword,shield,lantern".
	ds.seek_end(-7);
	alert("example", ds.read()); // Displays "lantern".
}
```
