# inflating_reader
Decompresses data from the connected stream while you read.

1. `inflating_reader();`
2. `inflating_reader(datastream@ stream, compression_method compression = COMPRESSION_METHOD_ZLIB, const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments (2):
* datastream@ stream: the stream to connect to, which must be one that can be read.
* compression_method compression = COMPRESSION_METHOD_ZLIB: the format of the compressed data, a value of the compression_method enumeration.
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Remarks:
This stream can only be read. It has all the functions of the datastream class, which documents them, but it has no position, so seeking doesn't work.

A stream created without arguments has to be opened with its open function, which takes the same arguments as the second constructor. If the stream you give can't be used, the constructor throws an exception and open returns false.

Inflating means decompressing, and deflating means compressing. The format must be the one that was used to compress the data.

If the data is damaged or isn't compressed data at all, reading fails: you receive an empty string and the fail property becomes true.

The fail property is also true when you have simply reached the end. To tell the two cases apart, look at the bad property after the last read: it is only true if the data is damaged or incomplete.

Since the data is decompressed as you read it, you can process a compressed file that would be too big to hold in memory. Be careful with data that comes from other people: a few kilobytes can decompress to gigabytes. Read it in pieces and stop when you have received more than you expect, instead of calling read without an argument.

## Example:
```NVGT
void main() {
	datastream compressed(string_deflate("Compressed text"));
	inflating_reader reader(compressed);
	string result;
	while (true) {
		string piece = reader.read(1024);
		if (piece.empty()) break;
		result += piece;
		if (result.length() > 100000) {
			alert("Error", "This is much bigger than it should be.");
			return;
		}
	}
	alert("example", result); // Displays "Compressed text".
}
```
