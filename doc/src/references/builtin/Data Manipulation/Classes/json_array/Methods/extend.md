# extend
Append all elements from another JSON array to this one.

`json_array& json_array::extend(const json_array@+ array);`

## Arguments:
* const json_array@+ array: the array whose elements should be appended.

## Returns:
json_array&: a reference to this array for chaining.

## Remarks:
This method copies all elements from the source array to the end of this array. The source array is not modified. This is useful for combining arrays without nested array structures.

## Example:
```NVGT
void main() {
	json_array@ a = parse_json("[1, 2, 3]");
	json_array@ b = parse_json("[4, 5, 6]");
	a.extend(b);
	alert("Extended", a.stringify()); // [1,2,3,4,5,6]
}
```
