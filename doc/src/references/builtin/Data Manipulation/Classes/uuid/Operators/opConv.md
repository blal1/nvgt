# opConv
Explicitly convert a UUID to a string.

`string uuid::opConv() const;`

## Returns:
string: the UUID in its standard string form.

## Remarks:
This operator allows explicit conversion of a uuid to a string using the string() cast. The result is the same as calling to_string() - 32 lowercase hexadecimal digits in groups separated by hyphens, such as "6ba7b810-9dad-11d1-80b4-00c04fd430c8".

## Example:
```nvgt
void main() {
	uuid id = uuid_generate();
	string s = string(id); // Explicit conversion
	alert("UUID", s);
}
```
