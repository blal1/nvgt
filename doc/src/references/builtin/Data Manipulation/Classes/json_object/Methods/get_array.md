# get_array
Get a nested JSON array by key.

`json_array@ json_object::get_array(const string&in key) const;`

## Arguments:
* const string&in key: the key of the element to retrieve.

## Returns:
json_array@: a handle to the nested array, or null if the key doesn't exist or the value is not an array.

## Remarks:
This method provides type-safe access to nested arrays. Use is_array() first to check if the value at the given key is actually an array.

## Example:
```NVGT
void main() {
	json_object@ data = parse_json("""{"items": [1, 2, 3], "name": "test"}""");
	json_array@ items = data.get_array("items");
	if (@items != null) {
		alert("Items count", items.size()); // 3
	}
}
```
