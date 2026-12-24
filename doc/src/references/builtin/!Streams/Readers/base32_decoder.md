# base32_decoder
Decodes base32 text from the connected stream while you read.

1. `base32_decoder();`
2. `base32_decoder(datastream@ stream, const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments (2):
* datastream@ stream: the stream to connect to, which must be one that can be read.
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Remarks:
This stream can only be read. It has all the functions of the datastream class, which documents them, but it has no position, so seeking doesn't work.

A stream created without arguments has to be opened with its open function, which takes the same arguments as the second constructor. If the stream you give can't be used, the constructor throws an exception and open returns false.

The letters must be uppercase. For a short string, the string_base32_decode function is simpler.

## Example:
```NVGT
void main() {
	datastream source("NBSWY3DP");
	base32_decoder decoder(source);
	alert("example", decoder.read()); // Displays "hello".
}
```
