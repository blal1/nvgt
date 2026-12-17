# opImplConv
Convert the var to a specific type.

```
int var::opImplConv() const;
uint var::opImplConv() const;
int64 var::opImplConv() const;
uint64 var::opImplConv() const;
int16 var::opImplConv() const;
uint16 var::opImplConv() const;
float var::opImplConv() const;
double var::opImplConv() const;
bool var::opImplConv() const;
string var::opImplConv() const;
json_object@ var::opImplCast() const;
json_array@ var::opImplCast() const;
```

## Remarks:
These operators allow converting a var's value to a specific type using type casting syntax. The var's value is converted to the requested type.

For json_object and json_array, the operator returns a handle that may be null if the var does not contain that type.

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
