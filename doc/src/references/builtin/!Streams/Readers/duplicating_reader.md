# duplicating_reader
Copies everything that is read through it to other streams.

1. `duplicating_reader();`
2. `duplicating_reader(datastream@ stream, const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments (2):
* datastream@ stream: the stream to connect to, which must be one that can be read.
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Methods:
* `duplicating_reader@ add(datastream@ stream);`: add a stream that will also receive the data. The return value is this stream, so that calls can be chained. An exception is thrown if the stream you add can't be written.
* `duplicating_reader@ opAdd(datastream@ stream);`: the `+` operator, which does the same thing as add.
* `duplicating_reader@ opAddAssign(datastream@ stream);`: the `+=` operator, which does the same thing too.

## Remarks:
This stream can only be read. It has all the functions of the datastream class, which documents them, but it has no position, so seeking doesn't work.

A stream created without arguments has to be opened with its open function, which takes the same arguments as the second constructor. If the stream you give can't be used, the constructor throws an exception and open returns false.

Without any stream added, this only passes the data on. Add one or more streams that can be written, and each of them receives what you read, as you read it. What you never read is not copied.

This lets you do two things in a single pass, such as decompressing a file while keeping a copy of the original.

## Example:
```NVGT
void main() {
	datastream source("one two"), copy;
	duplicating_reader reader(source);
	reader.add(copy);
	alert("example", reader.read(3)); // Displays "one".
	alert("example", copy.str()); // Also displays "one", because the rest was not read yet.
	reader.close();
}
```
