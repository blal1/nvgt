# opAssign
Assign another JSON object to this one.

`json_object& json_object::opAssign(json_object@+ other);`

## Arguments:
* json_object@+ other: a handle to the JSON object to copy.

## Returns:
json_object&: a reference to this object after assignment.

## Remarks:
This operator copies all key-value pairs from the source object to this object, replacing any existing contents. The source object is not modified.

## Example:
```nvgt
void main() {
	json_object@ a = parse_json("""{"x": 1, "y": 2}""");
	json_object@ b;
	@b = @a; // Handle assignment
	json_object c;
	c = a; // Value assignment using opAssign
	alert("Copy", c.stringify());
}
```
