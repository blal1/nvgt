# opAssign
Assign a value to the var.

```
var& var::opAssign(int value);
var& var::opAssign(uint value);
var& var::opAssign(int64 value);
var& var::opAssign(uint64 value);
var& var::opAssign(int16 value);
var& var::opAssign(uint16 value);
var& var::opAssign(float value);
var& var::opAssign(double value);
var& var::opAssign(bool value);
var& var::opAssign(const string&in value);
var& var::opAssign(const var&in value);
var& var::opAssign(const json_object&in value);
var& var::opAssign(const json_array&in value);
```

## Remarks:
The assignment operator allows storing any supported type in a var. The previous value is replaced.

This operator is invoked using the standard `=` syntax.

## Example:
```NVGT
void main() {
	var v;
	
	v = 42;
	alert("Integer", int(v));
	
	v = "Hello";
	alert("String", string(v));
	
	v = 3.14;
	alert("Double", double(v));
	
	v = true;
	alert("Boolean", bool(v) ? "true" : "false");
}
```
