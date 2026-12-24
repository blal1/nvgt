# json_array
A JSON array: a list of values, which can be of different types.

1. `json_array();`
2. `json_array(json_array@ other);`

## Arguments (2):
* json_array@ other: an array to copy.

## Remarks:
See the json_object class for a presentation of JSON and of the way values are converted.

Positions start at 0. Reading a position that doesn't exist gives an empty var, and writing to one past the end fills the gap with null values.

As with json_object, objects and arrays that are inside an array are shared and not copied, and an array can never be put in itself.

## Example:
```NVGT
void main() {
	json_array items = {"sword", "shield", 25};
	items.add(true);
	alert("As text", items.stringify()); // Displays ["sword","shield",25,true]
	json_array@ levels = parse_json("""[{"name": "Forest"}, {"name": "Cave"}]""");
	for (uint i = 0; i < levels.length(); i++) {
		json_object@ level = levels.get_object(i);
		if (@level == null) continue; // This value is not an object.
		string name = level["name"];
		alert("Level " + (i + 1), name);
	}
}
```
