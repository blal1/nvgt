# deflating_writer
Compresses everything it receives and writes the result to the connected stream.

1. `deflating_writer();`
2. `deflating_writer(datastream@ stream, compression_method compression = COMPRESSION_METHOD_ZLIB, int level = 9, const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments (2):
* datastream@ stream: the stream to connect to, which must be one that can be written.
* compression_method compression = COMPRESSION_METHOD_ZLIB: the format to produce, a value of the compression_method enumeration.
* int level = 9: how hard to try, from 0 which doesn't compress at all, and 1 which is the quickest, to 9 which gives the smallest result.
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Remarks:
This stream can only be written. It has all the functions of the datastream class, which documents them, but it has no position, so seeking doesn't work and `write()` returns 0 even when it succeeds. Check the good property instead.

A stream created without arguments has to be opened with its open function, which takes the same arguments as the second constructor. If the stream you give can't be used, the constructor throws an exception and open returns false.

Close this stream when you have written everything, before the stream it is connected to. The last bytes are only written at that time. Without this, the data can't be decompressed.

Text, maps and other repetitive data usually become much smaller. Sounds in ogg or mp3 format and images in png or jpg format are already compressed, so there is little to gain with them.

For a short string, the string_deflate function is simpler.

## Example:
```NVGT
void main() {
	datastream output;
	deflating_writer writer(output);
	for (int i = 0; i < 100; i++) writer.write("grass,");
	writer.close();
	alert("example", "600 bytes became " + output.str().length());
	alert("example", string_inflate(output.str()).length()); // Displays 600.
}
```
