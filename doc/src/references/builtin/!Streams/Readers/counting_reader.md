# counting_reader
Counts the bytes and the lines that are read through it.

1. `counting_reader();`
2. `counting_reader(datastream@ stream, const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments (2):
* datastream@ stream: the stream to connect to, which must be one that can be read.
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Properties:
* const int64 chars: the number of bytes read so far, line endings included.
* const int64 lines: the number of lines that were started so far. After the first byte it is 1.
* const int64 current_line: the number of the current line. It is the same as lines unless you change it with set_current_line.

These are -1 if the stream is not open.

## Methods:
* `void reset();`: set all the counts to 0.
* `void set_current_line(int64 line);`: change the number of the current line, which then goes on from there. This doesn't change lines.
* `void add_chars(int64 count);`: add to the number of bytes, for data that didn't go through this stream.
* `void add_lines(int64 count);`: add to both numbers of lines.
* `void add_pos(int64 count);`: move the position within the current line that the stream keeps. Scripts can't read this position back.

## Remarks:
This stream can only be read. It has all the functions of the datastream class, which documents them, but it has no position, so seeking doesn't work.

A stream created without arguments has to be opened with its open function, which takes the same arguments as the second constructor. If the stream you give can't be used, the constructor throws an exception and open returns false.

The data is not changed. The main use is to tell where an error is in a text file, as in the example.

Don't confuse these counts with the pos property, which is always -1 for this stream.

## Example:
```NVGT
void main() {
	datastream config("speed=5\nlives=3\nwhat is this\nlevel=1\n");
	counting_reader reader(config);
	while (true) {
		string line = reader.read_line();
		if (reader.fail) break;
		if (line.find("=") < 0) alert("Error", "Line " + reader.lines + " is not valid: " + line); // Displays "Line 3 is not valid: what is this".
	}
}
```
