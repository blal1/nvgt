# NEWLINE_CRLF
The carriage return + line feed line ending sequence.

`const string spec::NEWLINE_CRLF;`

## Remarks:
This constant contains the Windows-style line ending (`"\r\n"` or `\x0D\x0A`).

CRLF is the standard line ending on Windows and is also used in many internet protocols (HTTP, SMTP, FTP control connections, etc.). Use this constant when you need to ensure Windows-compatible line endings or protocol compliance.

## Example:
```NVGT
void main() {
	// Ensure Windows-style line endings for a text file
	datastream output;
	line_converting_writer converter(output, spec::NEWLINE_CRLF);
	
	converter.write("Line 1\n");
	converter.write("Line 2\n");
	converter.close();
	alert("Length", output.str().length()); // Displays 16: each line is 6 characters followed by 2 characters of line ending.
}
```
