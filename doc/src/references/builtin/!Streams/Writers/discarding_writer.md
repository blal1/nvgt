# discarding_writer
A stream that ignores everything written to it.

`discarding_writer(const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments:
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Remarks:
Use it where a stream is required but you don't need the data, for example at the end of a chain that only counts. The `write()` function returns 0 although it succeeds, because this stream has no position.

## Example:
```NVGT
void main() {
	discarding_writer nowhere;
	counting_writer counter(nowhere);
	counter.write("one\ntwo\nthree");
	alert("example", counter.lines); // Displays 3.
}
```
