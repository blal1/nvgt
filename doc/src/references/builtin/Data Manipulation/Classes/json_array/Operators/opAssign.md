# opAssign
Assign another JSON array to this one.

`json_array& json_array::opAssign(json_array@+ other);`

## Arguments:
* json_array@+ other: a handle to the JSON array to copy.

## Returns:
json_array&: a reference to this array after assignment.

## Remarks:
This operator copies all elements from the source array to this array, replacing any existing contents. The source array is not modified.

## Example:
```nvgt
void main() {
	json_array@ a = parse_json("[1, 2, 3]");
	json_array@ b;
	@b = @a; // Handle assignment
	json_array c;
	c = a; // Value assignment using opAssign
	a.add(4);
	alert("Original", a.stringify()); // [1,2,3,4]
	alert("Copy", c.stringify()); // May or may not include 4 depending on sharing
}
```
