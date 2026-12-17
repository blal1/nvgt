# opPostInc
Increment the var's value by one.

`var& var::opPostInc();`

## Returns:
var&: a reference to the var after incrementing.

## Remarks:
This operator increments the var's numeric value by one. The var must contain a numeric type.

## Example:
```NVGT
void main() {
	var v = 10;
	v++;
	alert("After v++", int(v));
	
	v++;
	v++;
	alert("After two more increments", int(v));
}
```
