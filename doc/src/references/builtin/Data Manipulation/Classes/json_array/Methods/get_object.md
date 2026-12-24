# get_object
Get a nested JSON object at the specified index.

`json_object@ json_array::get_object(uint index) const;`

## Arguments:
* uint index: the index of the element to retrieve.

## Returns:
json_object@: a handle to the nested object, or null if the element is not an object or index is out of bounds.

## Remarks:
This method provides type-safe access to nested objects within an array. Use is_object() first to check if the element at the given index is actually an object.

## Example:
```NVGT
void main() {
	json_array@ users = parse_json("""[{"name": "Alice"}, {"name": "Bob"}]""");
	json_object@ first_user = users.get_object(0);
	if (@first_user != null) {
		alert("First user", string(first_user["name"])); // Alice
	}
}
```
