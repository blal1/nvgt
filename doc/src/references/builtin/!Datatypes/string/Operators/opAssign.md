# opAssign
Assign a value to this string.

```
string& string::opAssign(const string&in other);
string& string::opAssign(double value);
string& string::opAssign(float value);
string& string::opAssign(int64 value);
string& string::opAssign(uint64 value);
string& string::opAssign(bool value);
string& string::opAssign(const var&in value);
```

## Arguments:
* The value to assign (various types supported).

## Returns:
string&: a reference to this string after assignment.

## Remarks:
The = operator allows assigning a new value to a string. When used with non-string types, the value is automatically converted to its string representation, completely replacing the previous content. Floating-point numbers are written with up to 15 significant digits, and without a fraction if they are whole: 3.0 becomes "3".

## Example:
```NVGT
void main() {
	string s;
	s = "Hello";
	alert("String", s);
	
	s = 12345;
	alert("From int", s);
	
	s = 3.14159;
	alert("From float", s);
	
	s = true;
	alert("From bool", s);
}
```
