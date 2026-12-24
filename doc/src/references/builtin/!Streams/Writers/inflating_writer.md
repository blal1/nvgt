# inflating_writer
Decompresses everything it receives and writes the result to the connected stream.

1. `inflating_writer();`
2. `inflating_writer(datastream@ stream, compression_method compression = COMPRESSION_METHOD_ZLIB, const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments (2):
* datastream@ stream: the stream to connect to, which must be one that can be written.
* compression_method compression = COMPRESSION_METHOD_ZLIB: the format of the compressed data, a value of the compression_method enumeration.
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Remarks:
This stream can only be written. It has all the functions of the datastream class, which documents them, but it has no position, so seeking doesn't work and `write()` returns 0 even when it succeeds. Check the good property instead.

A stream created without arguments has to be opened with its open function, which takes the same arguments as the second constructor. If the stream you give can't be used, the constructor throws an exception and open returns false.

Close this stream when you have written everything, before the stream it is connected to. The last bytes are only written at that time.

This is useful when compressed data arrives in pieces, for example from the network: write each piece as it comes, and the decompressed data appears in the connected stream.

## Example:
```NVGT
void main() {
	string compressed = string_deflate("This text arrived in two pieces.");
	datastream output;
	inflating_writer writer(output);
	writer.write(compressed.substr(0, 10));
	writer.write(compressed.substr(10));
	writer.close();
	alert("example", output.str()); // Displays "This text arrived in two pieces."
}
```
