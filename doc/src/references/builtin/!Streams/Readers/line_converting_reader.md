# line_converting_reader
Converts the line endings of the text from the connected stream while you read.

1. `line_converting_reader();`
2. `line_converting_reader(datastream@ stream, const string&in line_ending = spec::NEWLINE_DEFAULT, const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments (2):
* datastream@ stream: the stream to connect to, which must be one that can be read.
* const string&in line_ending = spec::NEWLINE_DEFAULT: the line ending to use, usually one of the spec::NEWLINE constants.
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Remarks:
This stream can only be read. It has all the functions of the datastream class, which documents them, but it has no position, so seeking doesn't work.

A stream created without arguments has to be opened with its open function, which takes the same arguments as the second constructor. If the stream you give can't be used, the constructor throws an exception and open returns false.

Carriage returns, line feeds, and carriage returns followed by a line feed are all recognized as line endings, even mixed in the same text, and each of them becomes the one you chose.

Converting to `spec::NEWLINE_LF` is the easiest way to read a text file that may have been made on any system, because read_line then never leaves a carriage return at the end of a line. Files in NVGT are always read exactly as they are, unlike in BGT where opening a file in text mode converted its line endings on Windows.

Don't use this on data that isn't text, it would be damaged.

## Example:
```NVGT
void main() {
	datastream text("made on Windows\r\nmade on Linux\nmade on an old Mac\rend");
	line_converting_reader reader(text, spec::NEWLINE_LF);
	while (true) {
		string line = reader.read_line();
		if (reader.fail) break;
		alert("Line", line);
	}
}
```
