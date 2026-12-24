# get_array
Get a nested JSON array at the specified index.

`json_array@ json_array::get_array(uint index) const;`

## Arguments:
* uint index: the index of the element to retrieve.

## Returns:
json_array@: a handle to the nested array, or null if the element is not an array or index is out of bounds.

## Remarks:
This method provides type-safe access to nested arrays. Use is_array() first to check if the element at the given index is actually an array.

## Example:
```NVGT
void main() {
	json_array@ data = parse_json("[[1, 2], [3, 4], [5, 6]]");
	json_array@ first = data.get_array(0);
	if (@first != null) {
		alert("First element", first.stringify()); // [1,2]
	}
}
```
