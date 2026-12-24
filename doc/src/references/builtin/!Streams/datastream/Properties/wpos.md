# wpos
The current write position of the stream, in bytes from its beginning.

`const int64 wpos;`

## Remarks:
This is -1 if the stream can't be written to or has no position. Use the wseek function to change it.

## Example:
```NVGT
void main() {
	datastream ds("hello");
	ds.read(2);
	alert("example", ds.wpos); // Displays 0, since nothing was written yet.
}
```
