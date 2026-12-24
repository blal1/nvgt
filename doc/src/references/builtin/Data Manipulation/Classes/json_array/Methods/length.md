# length
Get the number of elements in the JSON array.

`uint json_array::length();`

## Returns:
uint: the number of elements in the array.

## Remarks:
This method is an alias for size() and returns the same value. It is provided for convenience and familiarity with other languages that use length for array sizes.

## Example:
```NVGT
void main() {
	json_array@ arr = parse_json("[1, 2, 3, 4, 5]");
	alert("Length", arr.length()); // 5
	// Equivalent to:
	alert("Size", arr.size()); // 5
}
```
