# line_converting_writer
Converts the line endings of the text it receives and writes it to the connected stream.

1. `line_converting_writer();`
2. `line_converting_writer(datastream@ stream, const string&in line_ending = spec::NEWLINE_DEFAULT, const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments (2):
* datastream@ stream: the stream to connect to, which must be one that can be written.
* const string&in line_ending = spec::NEWLINE_DEFAULT: the line ending to use, usually one of the spec::NEWLINE constants.
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Remarks:
This stream can only be written. It has all the functions of the datastream class, which documents them, but it has no position, so seeking doesn't work and `write()` returns 0 even when it succeeds. Check the good property instead.

A stream created without arguments has to be opened with its open function, which takes the same arguments as the second constructor. If the stream you give can't be used, the constructor throws an exception and open returns false.

Close this stream when you have written everything, before the stream it is connected to. The last bytes are only written at that time.

With the default line ending, you can simply write "\n" everywhere in your script and get a file that looks right in the text editors of the platform the game runs on.

## Example:
```NVGT
void main() {
	datastream output;
	line_converting_writer writer(output, spec::NEWLINE_CRLF);
	writer.write("one\ntwo\n");
	writer.close();
	alert("example", output.str().length()); // Displays 10: the 2 line endings now take 2 bytes each.
}
```
