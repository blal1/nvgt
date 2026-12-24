# base64_encoder
Writes everything it receives to the connected stream in base64.

1. `base64_encoder();`
2. `base64_encoder(datastream@ stream, int options = 0, const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments (2):
* datastream@ stream: the stream to connect to, which must be one that can be written.
* int options = 0: a value of the string_base64_options enumeration.
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Remarks:
This stream can only be written. It has all the functions of the datastream class, which documents them, but it has no position, so seeking doesn't work and `write()` returns 0 even when it succeeds. Check the good property instead.

A stream created without arguments has to be opened with its open function, which takes the same arguments as the second constructor. If the stream you give can't be used, the constructor throws an exception and open returns false.

Close this stream when you have written everything, before the stream it is connected to. The last bytes are only written at that time.

With the default options, a carriage return and a line feed are added after every 72 characters, which base64_decoder ignores. If you want a single line, use the string_base64_encode function.

Base64 is not encryption: anyone can decode it.

## Example:
```NVGT
void main() {
	datastream output;
	base64_encoder encoder(output);
	encoder.write("hello");
	encoder.close();
	alert("example", output.str()); // Displays "aGVsbG8=".
}
```
