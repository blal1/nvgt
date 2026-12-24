# hex_encoder
Writes everything it receives to the connected stream in hexadecimal.

1. `hex_encoder();`
2. `hex_encoder(datastream@ stream, const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments (2):
* datastream@ stream: the stream to connect to, which must be one that can be written.
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Remarks:
This stream can only be written. It has all the functions of the datastream class, which documents them, but it has no position, so seeking doesn't work and `write()` returns 0 even when it succeeds. Check the good property instead.

A stream created without arguments has to be opened with its open function, which takes the same arguments as the second constructor. If the stream you give can't be used, the constructor throws an exception and open returns false.

Close this stream when you have written everything, before the stream it is connected to. The last bytes are only written at that time.

Each byte becomes 2 characters, with lowercase letters. A line feed is added after every 72 characters, which hex_decoder ignores when it reads the data. If you want a single line, use the string_to_hex function.

## Example:
```NVGT
void main() {
	datastream output;
	hex_encoder encoder(output);
	encoder.write("hello");
	encoder.close();
	alert("example", output.str()); // Displays 68656c6c6f.
}
```
