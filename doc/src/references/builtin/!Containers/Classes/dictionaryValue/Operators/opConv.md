# opConv and opCast
Read the value by converting it to the type you need.

1. `int64 dictionaryValue::opConv();`
2. `double dictionaryValue::opConv();`
3. `void dictionaryValue::opConv(?&out value);`
4. `void dictionaryValue::opCast(?&out value);`

## Arguments:
* ?&out value (3 and 4): the variable that receives the value. The compiler passes it for you.

## Returns:
1. int64: the value as a whole number.
2. double: the value as a number with a fraction.

## Remarks:
The first three versions are used by conversions such as `int(v)`, `double(v)`, `bool(v)` and `string(v)`, and the fourth one by `cast<my_class>(v)`.

No exception is thrown if the value doesn't fit. Instead, you receive a default value:

* A number or boolean can be converted to any other number type. The fraction is cut off if necessary, and true becomes 1.
* A string or another object converted to a number gives 0, even if the string contains digits. Read it with `string(v)` and convert that.
* Converted to bool, a number is true unless it is 0, and a string or an object is always true.
* A number or boolean converted to a string gives its text.
* A cast to a class gives null if the value is something else.

Use dictionary::get if you need to know whether an entry had the right type.

## Example:
```NVGT
void main() {
	dictionary d = {{"price", 2.75}, {"code", "42"}};
	alert("Price", double(d["price"])); // 2.75
	alert("Whole coins", int(d["price"])); // 2
	alert("Code read as a number", int(d["code"])); // 0, because it is a string.
	alert("Code converted from the string", parse_int(string(d["code"]))); // 42
}
```
