# NEWLINE_DEFAULT
The default line ending sequence for the current platform.

`const string spec::NEWLINE_DEFAULT;`

## Remarks:
This constant contains the platform-appropriate line ending:
* On Windows: `"\r\n"` (carriage return + line feed)
* On Unix/Linux/macOS: `"\n"` (line feed only)

Use this constant with line-converting streams when you want to convert text to the native format of the current system.

## Example:
```NVGT
void main() {
	// Convert any line endings to the system default
	datastream input("line1\nline2\r\nline3\r");
	line_converting_reader converter(input, spec::NEWLINE_DEFAULT);
	string text = converter.read(); // All the line endings are now those of this platform.
	alert("Lines", text);
}
```
