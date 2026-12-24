# counting_writer
Counts the bytes and the lines that are written through it.

1. `counting_writer();`
2. `counting_writer(datastream@ stream, const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments (2):
* datastream@ stream: the stream to connect to, which must be one that can be written.
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Properties:
* const int64 chars: the number of bytes written so far, line endings included.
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
This stream can only be written. It has all the functions of the datastream class, which documents them, but it has no position, so seeking doesn't work and `write()` returns 0 even when it succeeds. Check the good property instead.

A stream created without arguments has to be opened with its open function, which takes the same arguments as the second constructor. If the stream you give can't be used, the constructor throws an exception and open returns false.

The data is written to the connected stream without being changed. If you only want to count and don't need the data, connect this to a discarding_writer.

## Example:
```NVGT
void main() {
	datastream output;
	counting_writer writer(output);
	writer.write("first line\n");
	writer.write("second line\n");
	alert("example", writer.chars + " bytes and " + writer.lines + " lines"); // Displays "23 bytes and 2 lines".
	writer.close();
}
```
