# opPostDec
Decrement the var's value by one.

`var& var::opPostDec();`

## Returns:
var&: a reference to the var after decrementing.

## Remarks:
This operator decrements the var's numeric value by one. The var must contain a numeric type.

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
