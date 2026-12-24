# base64_decoder
Decodes base64 text from the connected stream while you read.

1. `base64_decoder();`
2. `base64_decoder(datastream@ stream, int options = 0, const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments (2):
* datastream@ stream: the stream to connect to, which must be one that can be read.
* int options = 0: a value of the string_base64_options enumeration.
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Remarks:
This stream can only be read. It has all the functions of the datastream class, which documents them, but it has no position, so seeking doesn't work.

A stream created without arguments has to be opened with its open function, which takes the same arguments as the second constructor. If the stream you give can't be used, the constructor throws an exception and open returns false.

With the default options, the text must be complete, with the = characters at its end. Pass STRING_BASE64_PADLESS to accept text without them, and STRING_BASE64_URL or STRING_BASE64_URL_PADLESS for the variant that is used in web addresses. Data that doesn't follow these rules makes reading fail, and you receive an empty string.

Note that the string_base64_decode function has a different default: it accepts missing = characters unless told otherwise.

## Example:
```NVGT
void main() {
	datastream source("aGVsbG8=");
	base64_decoder decoder(source);
	alert("example", decoder.read()); // Displays "hello".
}
```
