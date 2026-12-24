# opPostDec
Decrement the var's value by one.

`var& var::opPostDec();`

## Returns:
var&: a reference to the var after decrementing.

## Remarks:
This operator decrements the var's numeric value by one. If the var contains something else, such as a string, an exception is thrown.

Unlike with normal numbers, the expression `v--` returns the var itself after the change, and not the old value.

## Example:
```NVGT
void main() {
	var v = 10;
	v--;
	alert("After v--", int(v));
	
	v--;
	v--;
	alert("After two more decrements", int(v));
}
```
