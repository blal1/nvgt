# opAssign
Assign another JSON array to this one.

`json_array& json_array::opAssign(json_array@+ other);`

## Arguments:
* json_array@+ other: a handle to the JSON array to copy.

## Returns:
json_array&: a reference to this array after assignment.

## Remarks:
This replaces the contents of this array with those of the other one. Values added to one of them later don't appear in the other. However, objects and arrays that are inside the array are shared by both and not copied.

To make two variables refer to the same array instead, use a handle assignment with `@`.

## Example:
```NVGT
void main() {
	json_array@ a = parse_json("[1, 2, 3]");
	json_array c;
	c = a; // Copies the values.
	a.add(4);
	alert("Original", a.stringify()); // [1,2,3,4]
	alert("Copy", c.stringify()); // [1,2,3]
}
```
