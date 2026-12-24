# opAdd
Concatenate a string with another value, using the + operator.

1. `string string::opAdd(const string&in other) const;`
2. `string string::opAdd(T value) const;`
3. `string string::opAdd(const var&in value) const;`
4. `string string::opAdd_r(T value) const;`

## Arguments:
* const string&in other (1): the string to append.
* T value (2): the number or boolean to append. T is one of int64, uint64, float, double or bool. Smaller whole numbers such as int are converted automatically.
* const var&in value (3): the var whose content is appended as text.
* T value (4): the number or boolean on the left side of the operator, which comes first in the result.

## Returns:
string: a new string that contains both values, one after the other.

## Remarks:
Numbers and booleans are converted to text as described for the = operator. The fourth version is what makes expressions such as `5 + " lives"` work, where the string is on the right side.

The operator is applied from left to right. Therefore `"Sum: " + 2 + 3` is "Sum: 23", because the 2 is appended first. Write `"Sum: " + (2 + 3)` to add the numbers.

## Example:
```NVGT
void main() {
	string hello = "Hello";
	string result = hello + " World";
	alert("Concatenated", result);
	
	string count = "Count: " + 42;
	alert("With number", count);
	
	string flag = "Active: " + true;
	alert("With bool", flag);
}
```
