# read_line
Read a line of text.

`string read_line();`

## Returns:
string: the next line without its line ending, or an empty string if there was nothing left to read.

## Remarks:
A line ends with a line feed character, which is read but not returned. In a file made on Windows, lines end with a carriage return and a line feed: the carriage return is then the last character of the returned string. Remove it with `trim_whitespace_right()`, or read the file through a line_converting_reader that converts line endings to `spec::NEWLINE_LF`.

An empty string can mean that the line is empty, so it doesn't tell you that the end was reached. The fail property does: it becomes true when there was no line to read. If the last line doesn't end with a line feed, eof becomes true when it is read, but fail doesn't because there was something to return. That is why the loop below checks fail.

## Example:
```NVGT
void main() {
	datastream levels("Forest\r\nCave\n\nCastle");
	int count = 0;
	while (true) {
		string line = levels.read_line();
		if (levels.fail) break;
		line = line.trim_whitespace_right();
		if (line.empty()) continue; // Ignore empty lines.
		count++;
		alert("Level " + count, line);
	}
}
```
