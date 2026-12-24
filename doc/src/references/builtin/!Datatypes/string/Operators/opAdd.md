# opAdd
Concatenate a string with another value.

```
string string::opAdd(const string&in other);
string string::opAdd(double value);
string string::opAdd(float value);
string string::opAdd(int64 value);
string string::opAdd(uint64 value);
string string::opAdd(bool value);
string string::opAdd(const var&in value);
```

## Arguments:
* The value to append to this string (various types supported).

## Returns:
string: a new string containing this string followed by the string representation of the other value.

## Remarks:
The + operator allows concatenating strings with other strings or with numeric and boolean values. When used with non-string types, the value is automatically converted to its string representation. This also works if the string is on the right side, as in `5 + " lives"`.

The operator is applied from left to right. Therefore `"Sum: " + 2 + 3` is "Sum: 23", because the 2 is appended first. Write `"Sum: " + (2 + 3)` to add the numbers.

## Example:
```NVGT
void main() {
	string hello = "Hello";
	string result = hello + " World";
	alert("Concatenated", result);
	
	string count = "Count: " + 42;
	alert("With number", count);
	
	string flag = "Active: " + true;
	alert("With bool", flag);
}
```
