# parse_json
Parse a JSON string into a var object.

1. `var@ parse_json(const string&in payload);`
2. `var@ parse_json(datastream@+ stream);`

## Arguments (1):
* const string&in payload: the JSON string to parse.

## Arguments (2):
* datastream@+ stream: a datastream containing JSON data to parse.

## Returns:
var@: a handle to a var object containing the parsed JSON data, or null on parse error.

## Remarks:
This function parses a JSON string and returns a var object that can hold any JSON value: objects, arrays, strings, numbers, booleans, or null.

For JSON objects, the returned var can be cast to a `json_object@`. For JSON arrays, it can be cast to a `json_array@`. For primitive values, use the appropriate type conversion.

If the JSON is malformed, the function throws an exception. Use a try-catch block to handle parse errors gracefully.

## Example:
```NVGT
void main() {
	string json_text = '{"name": "Player", "score": 1000, "active": true}';
	
	var@ result = parse_json(json_text);
	if (@result == null) {
		alert("Error", "Failed to parse JSON");
		return;
	}
	
	// Cast to json_object for object access
	json_object@ obj = cast<json_object@>(result);
	if (@obj != null) {
		alert("Name", string(obj["name"]));
		alert("Score", int(obj["score"]));
	}
	
	// Parse a JSON array
	string array_json = '[1, 2, 3, 4, 5]';
	var@ arr_result = parse_json(array_json);
	json_array@ arr = cast<json_array@>(arr_result);
	if (@arr != null) {
		alert("Array length", arr.length());
	}
}
```
