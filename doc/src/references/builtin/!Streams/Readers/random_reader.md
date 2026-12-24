# random_reader
An endless source of random bytes.

`random_reader(const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments:
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Remarks:
This stream isn't connected to another one, and it never ends. Always say how much you want to read: `read()` without an argument, read_line and other functions that go on until they find something may never return.

It is mostly useful for tests, or to fill a file with random data. To get random bytes for a key or a token, call the random_bytes function, which asks the operating system for them. For the random numbers of a game, use the random function or one of the random generator classes.

## Example:
```NVGT
void main() {
	random_reader r;
	alert("4 random bytes", string_to_hex(r.read(4)));
	alert("A random number", r.read_uint());
}
```
