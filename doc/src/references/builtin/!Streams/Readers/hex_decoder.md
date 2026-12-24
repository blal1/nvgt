# hex_decoder
Decodes hexadecimal text from the connected stream while you read.

1. `hex_decoder();`
2. `hex_decoder(datastream@ stream, const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments (2):
* datastream@ stream: the stream to connect to, which must be one that can be read.
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Remarks:
This stream can only be read. It has all the functions of the datastream class, which documents them, but it has no position, so seeking doesn't work.

A stream created without arguments has to be opened with its open function, which takes the same arguments as the second constructor. If the stream you give can't be used, the constructor throws an exception and open returns false.

Spaces and line breaks in the text are ignored, and letters can be uppercase or lowercase. If a character is not a hexadecimal digit, reading fails: you receive an empty string and the good property becomes false.

For a short string, the hex_to_string function is simpler.

## Example:
```NVGT
void main() {
	datastream source("68 65 6c 6c 6f");
	hex_decoder decoder(source);
	alert("example", decoder.read()); // Displays "hello".
}
```
