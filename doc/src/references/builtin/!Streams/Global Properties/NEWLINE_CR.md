# NEWLINE_CR
The carriage return line ending sequence.

`const string spec::NEWLINE_CR;`

## Remarks:
This constant contains a single carriage return character (`"\r"` or `\x0D`).

Carriage return alone was historically used as a line ending on classic Mac OS (pre-OS X) and some older systems. It is rarely used today, but may be encountered in legacy files.

## Example:
```nvgt
void main() {
	// Convert to classic Mac line endings (rarely needed)
	datastream input("line1\nline2");
	line_converting_writer converter(input, spec::NEWLINE_CR);
	
	string result = converter.read();
	// Lines are now separated by CR only
}
```
