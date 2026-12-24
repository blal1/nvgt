# deflating_reader
Compresses data from the connected stream while you read.

1. `deflating_reader();`
2. `deflating_reader(datastream@ stream, compression_method compression = COMPRESSION_METHOD_ZLIB, int level = 9, const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments (2):
* datastream@ stream: the stream to connect to, which must be one that can be read.
* compression_method compression = COMPRESSION_METHOD_ZLIB: the format to produce, a value of the compression_method enumeration.
* int level = 9: how hard to try, from 0 which doesn't compress at all, and 1 which is the quickest, to 9 which gives the smallest result.
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Remarks:
This stream can only be read. It has all the functions of the datastream class, which documents them, but it has no position, so seeking doesn't work.

A stream created without arguments has to be opened with its open function, which takes the same arguments as the second constructor. If the stream you give can't be used, the constructor throws an exception and open returns false.

What you read is the compressed form of what the connected stream contains. This is less common than deflating_writer, but useful when another function wants to read from a stream, for example to add a compressed copy of a file to a pack with `pack_file::add_stream()`.

## Example:
```NVGT
void main() {
	datastream source("ha ha ha ha ha ha ha ha ha ha ha ha ha ha");
	deflating_reader reader(source);
	string compressed = reader.read();
	alert("example", string_inflate(compressed)); // Displays the original text.
}
```
