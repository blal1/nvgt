# opAddAssign
Append a value to this string in place.

```
string& string::opAddAssign(const string&in other);
string& string::opAddAssign(double value);
string& string::opAddAssign(float value);
string& string::opAddAssign(int64 value);
string& string::opAddAssign(uint64 value);
string& string::opAddAssign(bool value);
string& string::opAddAssign(const var&in value);
```

## Arguments:
* The value to append (various types supported).

## Returns:
string&: a reference to this string after modification.

## Remarks:
The += operator appends a value to the end of this string. When used with non-string types, the value is automatically converted to its string representation. This is more efficient than using + and assigning the result when building strings incrementally.

## Example:
```NVGT
void main() {
	string message = "Items: ";
	for (int i = 1; i <= 3; i++) {
		message += i;
		if (i < 3) message += ", ";
	}
	alert("Result", message); // "Items: 1, 2, 3"
}
```
