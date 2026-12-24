# rpos
The current read position of the stream, in bytes from its beginning.

`const int64 rpos;`

## Remarks:
This is -1 if the stream can't be read from or has no position. Use the rseek function to change it.

## Example:
```NVGT
void main() {
	datastream ds("hello");
	ds.read(2);
	alert("example", ds.rpos); // Displays 2, since 2 bytes were read.
}
```
