# opAssign
Store a value in a var, using the = operator.

1. `var& var::opAssign(const T&in value);`
2. `var& var::opAssign(const var&in other);`
3. `var& var::opAssign(const json_object&in value) const;`
4. `var& var::opAssign(const json_array&in value) const;`

## Arguments:
* const T&in value (1): the value to store. T is one of int, uint, int16, uint16, int64, uint64, float, double, bool or string.
* const var&in other (2): another var, whose value is copied.
* value (3 and 4): the JSON object or array to store.

## Returns:
var&: this var.

## Remarks:
The previous value is replaced, and the var takes the type of the new one.

JSON objects and arrays are not copied. The var refers to the same one, so changes made through one of them are visible in the other.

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
