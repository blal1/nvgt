# opImplConv
Implicitly convert a UUID to a string.

`string uuid::opImplConv() const;`

## Returns:
string: the UUID in its standard string form.

## Remarks:
This operator allows a uuid to be used directly where a string is expected, such as in string concatenation or function parameters expecting strings. The format is 32 lowercase hexadecimal digits in groups separated by hyphens.

## Example:
```nvgt
void main() {
	uuid id = uuid_generate();
	string message = "Your ID is: " + id; // Implicit conversion
	alert("Info", message);
}
```
