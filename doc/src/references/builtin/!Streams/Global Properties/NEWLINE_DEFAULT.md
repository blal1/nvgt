# NEWLINE_DEFAULT
The default line ending sequence for the current platform.

`const string spec::NEWLINE_DEFAULT;`

## Remarks:
This constant contains the platform-appropriate line ending:
* On Windows: `"\r\n"` (carriage return + line feed)
* On Unix/Linux/macOS: `"\n"` (line feed only)

Use this constant with line-converting streams when you want to convert text to the native format of the current system.

## Example:
```nvgt
void main() {
	// Convert any line endings to the system default
	datastream input("line1\nline2\r\nline3\r");
	line_converting_reader converter(input, spec::NEWLINE_DEFAULT);
	
	string text = converter.read();
	// 'text' now has consistent line endings for this platform
}
```
