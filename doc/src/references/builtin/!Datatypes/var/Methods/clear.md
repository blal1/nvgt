# clear
Remove the value from the var, making it empty.

`void var::clear();`

## Remarks:
After calling clear(), the var's `empty` property will be true. Any previous value is discarded.

## Example:
```NVGT
void main() {
	var v = 42;
	alert("Before clear", int(v));
	alert("Empty before", v.empty ? "yes" : "no");
	
	v.clear();
	alert("Empty after", v.empty ? "yes" : "no");
}
```
