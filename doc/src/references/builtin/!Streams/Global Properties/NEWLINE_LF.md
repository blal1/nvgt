# NEWLINE_LF
The line feed line ending sequence.

`const string spec::NEWLINE_LF;`

## Remarks:
This constant contains a single line feed character (`"\n"` or `\x0A`).

LF is the standard line ending on Unix, Linux, and modern macOS. It is also commonly used as the internal line ending in many programming languages and text processing tools, regardless of platform.

## Example:
```nvgt
void main() {
	// Ensure Unix-style line endings
	datastream output;
	line_converting_writer converter(output, spec::NEWLINE_LF);
	
	converter.write("Line 1\r\n");  // Input has Windows line endings
	converter.write("Line 2\r\n");
	
	// Output will have LF-only line endings
	string result = output.str();
	// result contains "Line 1\nLine 2\n"
}
```
