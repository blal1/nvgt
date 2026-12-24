# opAddAssign
Add a value to the var and store the result.

```
int var::opAddAssign(int value);
uint var::opAddAssign(uint value);
int16 var::opAddAssign(int16 value);
uint16 var::opAddAssign(uint16 value);
int64 var::opAddAssign(int64 value);
uint64 var::opAddAssign(uint64 value);
float var::opAddAssign(float value);
double var::opAddAssign(double value);
bool var::opAddAssign(bool value);
string var::opAddAssign(const string&in value);
```

## Returns:
The new value of the var after addition.

## Remarks:
This operator adds the value to the var and updates the var with the result. The var's value is converted to the type of the operand for the operation.

## Example:
```NVGT
void main() {
	var v = 10;
	v += 5;
	alert("After += 5", int(v));
	
	var s = "Hello";
	s += ", World!";
	alert("After string +=", string(s));
}
```
