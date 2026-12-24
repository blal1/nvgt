# base32_encoder
Writes everything it receives to the connected stream in base32.

1. `base32_encoder();`
2. `base32_encoder(datastream@ stream, bool padding = true, const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments (2):
* datastream@ stream: the stream to connect to, which must be one that can be written.
* bool padding = true: whether to add = characters at the end so that the length is a multiple of 8.
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Remarks:
This stream can only be written. It has all the functions of the datastream class, which documents them, but it has no position, so seeking doesn't work and `write()` returns 0 even when it succeeds. Check the good property instead.

A stream created without arguments has to be opened with its open function, which takes the same arguments as the second constructor. If the stream you give can't be used, the constructor throws an exception and open returns false.

Close this stream when you have written everything, before the stream it is connected to. The last bytes are only written at that time.

Base32 only uses uppercase letters and the digits 2 to 7. It takes more room than base64, but it is easier to read aloud or to type.

## Example:
```NVGT
void main() {
	datastream output;
	base32_encoder encoder(output, false);
	encoder.write("a");
	encoder.close();
	alert("example", output.str()); // Displays ME. With the padding it would be ME======.
}
```
