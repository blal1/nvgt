# opAssign
Assign another JSON object to this one.

`json_object& json_object::opAssign(json_object@+ other);`

## Arguments:
* json_object@+ other: a handle to the JSON object to copy.

## Returns:
json_object&: a reference to this object after assignment.

## Remarks:
This replaces the contents of this object with those of the other one. Keys added to one of them later don't appear in the other. However, objects and arrays that are inside the object are shared by both and not copied.

To make two variables refer to the same object instead, use a handle assignment with `@`.

## Example:
```NVGT
void main() {
	json_object@ a = parse_json("""{"x": 1, "y": 2}""");
	json_object c;
	c = a; // Copies the values.
	a["z"] = 3;
	alert("Original", a.stringify()); // {"x":1,"y":2,"z":3}
	alert("Copy", c.stringify()); // {"x":1,"y":2}
}
```
