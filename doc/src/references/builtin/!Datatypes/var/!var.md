# var
A dynamically typed variable that can hold a number, a boolean, a string, or JSON data.

The var type is a flexible container that can store integers, floats, doubles, booleans, strings, and even json_object or json_array handles. It automatically converts between types when needed and supports arithmetic and comparison operations.

## Constructors:
* `var()`: Create an empty var.
* `var(int value)`: Create a var containing an integer.
* `var(uint value)`: Create a var containing an unsigned integer.
* `var(int16 value)` and `var(uint16 value)`: Create a var containing a 16-bit integer.
* `var(int64 value)`: Create a var containing a 64-bit integer.
* `var(uint64 value)`: Create a var containing an unsigned 64-bit integer.
* `var(float value)`: Create a var containing a float.
* `var(double value)`: Create a var containing a double.
* `var(bool value)`: Create a var containing a boolean.
* `var(const string&in value)`: Create a var containing a string.
* `var(const json_object&in value)`: Create a var containing a JSON object.
* `var(const json_array&in value)`: Create a var containing a JSON array.

## Remarks:
The var type is primarily used for working with JSON data where the type of a value may not be known at compile time. It wraps the Poco::Dynamic::Var class.

Values can be extracted from a var by casting it to the desired type:
```
var v = 42;
int i = int(v);
string s = string(v); // "42"
```

If a conversion isn't possible, for example from the text "abc" to an int, from an empty var, or from a number that is too large for the type, an exception is thrown.

An empty var is only equal to another empty var. Compared with `==` to a number, a string or a boolean, the result is false, and with `!=` it is true. The operators `<` and `>` are false too, but `<=` and `>=` are true, so check the `empty` property first if you need to know which value is larger. To compare with a string, write the var on the left side, since a string on the left side converts the var first, which throws an exception if it is empty:
```
json_object data;
bool missing = data["score"] == 0; // false, because there is no score.
bool empty = data["score"].empty; // true
```

Arithmetic operations convert the var to the type of the right operand first, and return the result in that type:
```
var v = 10;
int result = v + 5; // 15
double result2 = v + 1.5; // 11.5
var s = "5";
int sum = s + 1; // 6, since the string is converted to an int.
string text = s + "1"; // 51
```

## Example:
```NVGT
void main() {
	// Create vars with different types
	var v_int = 42;
	var v_string = "Hello";
	var v_float = 3.14;
	var v_bool = true;
	
	// Type checking
	alert("Is integer", v_int.is_integer ? "yes" : "no");
	alert("Is string", v_string.is_string ? "yes" : "no");
	alert("Is numeric", v_float.is_numeric ? "yes" : "no");
	alert("Is boolean", v_bool.is_boolean ? "yes" : "no");
	
	// Type conversion
	string s = string(v_int);
	alert("Int as string", s);
	
	// Arithmetic
	var v = 10;
	v += 5;
	v++;
	alert("After arithmetic", int(v));
	
	// Comparison
	var a = 10;
	var b = 20;
	alert("a < b", a < b ? "yes" : "no");
}
```
