# opAdd
Add a value to the var.

```
int var::opAdd(int value) const;
uint var::opAdd(uint value) const;
int16 var::opAdd(int16 value) const;
uint16 var::opAdd(uint16 value) const;
int64 var::opAdd(int64 value) const;
uint64 var::opAdd(uint64 value) const;
float var::opAdd(float value) const;
double var::opAdd(double value) const;
bool var::opAdd(bool value) const;
string var::opAdd(const string&in value) const;
```

## Returns:
The sum of the var's value and the operand, in the type of the operand.

## Remarks:
The addition operator converts the var's value to the type of the right operand before performing the addition. For strings, this performs concatenation.

## Example:
```NVGT
void main() {
	var v = 10;
	
	int result_int = v + 5;
	alert("v + 5 (int)", result_int);
	
	double result_double = v + 2.5;
	alert("v + 2.5 (double)", result_double);
	
	var s = "Hello, ";
	string result_str = s + "World!";
	alert("String concatenation", result_str);
}
```
