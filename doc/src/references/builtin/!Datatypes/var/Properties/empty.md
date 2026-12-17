# empty
Check if the var contains no value.

`const bool empty { get; }`

## Remarks:
A var is empty if it was default-constructed and no value has been assigned to it, or if the `clear()` method was called.

## Example:
```NVGT
void main() {
	var v;
	alert("Initially empty", v.empty ? "yes" : "no");
	
	v = 42;
	alert("After assignment", v.empty ? "yes" : "no");
	
	v.clear();
	alert("After clear", v.empty ? "yes" : "no");
}
```
