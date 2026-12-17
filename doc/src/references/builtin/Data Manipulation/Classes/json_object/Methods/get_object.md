# get_object
Get a nested JSON object by key.

`json_object@ json_object::get_object(const string&in key) const;`

## Arguments:
* const string&in key: the key of the element to retrieve.

## Returns:
json_object@: a handle to the nested object, or null if the key doesn't exist or the value is not an object.

## Remarks:
This method provides type-safe access to nested objects. Use is_object() first to check if the value at the given key is actually an object.

## Example:
```nvgt
void main() {
	json_object@ data = parse_json("""{"user": {"name": "Alice", "age": 30}}""");
	json_object@ user = data.get_object("user");
	if (@user != null) {
		alert("User name", string(user["name"])); // Alice
	}
}
```
