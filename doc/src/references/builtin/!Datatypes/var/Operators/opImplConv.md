# opImplConv
Convert a var to a specific type.

1. `T var::opImplConv() const;`
2. `json_object@ var::opImplCast() const;`
3. `json_array@ var::opImplCast() const;`

## Returns:
1. T: the value, converted to the requested type. T is one of int, uint, int16, uint16, int64, uint64, float, double, bool or string.
2. json_object@: a handle to the JSON object in the var, or null if it contains something else.
3. json_array@: a handle to the JSON array in the var, or null if it contains something else.

## Remarks:
The first version is used by a conversion such as `int(v)`, and also when you assign a var to a variable or pass it to a function that expects one of these types. An exception is thrown if the value can't be converted.

The other two are used by a cast such as `cast<json_object>(v)`.

## Example:
```NVGT
void main() {
	var v = 42;
	
	// Explicit conversions
	int i = int(v);
	string s = string(v);
	double d = double(v);
	
	alert("As int", i);
	alert("As string", s);
	alert("As double", d);
	
	// JSON object extraction
	var json_var = parse_json('{"name": "test"}');
	json_object@ obj = cast<json_object@>(json_var);
	if (@obj != null) {
		alert("Got JSON object", "yes");
	}
}
```
