# opImplConv
Implicitly convert a path to a string.

`string path::opImplConv() const;`

## Returns:
string: the path as a string in the native platform format.

## Remarks:
This operator allows a path object to be used directly where a string is expected. The resulting string uses the native directory separator for the current platform (backslash on Windows, forward slash on Unix-like systems).

## Example:
```NVGT
void main() {
	spec::path p("C:/Users/Documents/file.txt");
	string s = p; // Implicit conversion
	alert("Path string", s);
	// Also works in concatenation:
	string message = "File located at: " + p;
	alert("Info", message);
}
```
