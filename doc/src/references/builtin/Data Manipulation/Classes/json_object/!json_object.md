# json_object
A JSON object: a set of values that each have a name.

1. `json_object();`
2. `json_object(json_object@ other);`

## Arguments (2):
* json_object@ other: an object to copy.

## Remarks:
JSON is a text format for structured data, which most programming languages and many web services can read. It is a good choice for configuration files, level descriptions and messages to a server, because people can read and edit it. A JSON object is similar to a dictionary, but its values can only be numbers, strings, true, false, null, other JSON objects and JSON arrays.

To read JSON text, call parse_json and assign the result to a `json_object@` or a `json_array@`, depending on whether the text starts with a brace or a bracket. To create JSON text, fill in an object and call its stringify function.

Values are read and written with `object["name"]`. What you get is a var, which converts itself to the type of the variable you assign it to. If there is no such name, the var is empty, and converting it to a number or a string throws an exception. Text that isn't a number throws one too when it is converted to a number. So for data that your game didn't write itself, use the get function with a default value, or check with exists first, and put the whole reading code in a try block.

An object can also be written directly in a script, as in the example. The names are always kept in alphabetical order, whatever the order in which they were added.

An object or array that you put into another one is not copied: if you change it later, the change is visible in both places. Similarly, the copy constructor and the assignment operator copy the list of values, but the objects and arrays inside it are shared with the original.

An object or array can be in several places at once, but never in itself, whether directly or through others. Trying to put it there throws an exception and changes nothing.

## Example:
```NVGT
void main() {
	json_object monster = {{"name", "wolf"}, {"health", 30}, {"flying", false}};
	monster["speed"] = 1.5;
	string text = monster.stringify();
	alert("As text", text); // Displays {"flying":false,"health":30,"name":"wolf","speed":1.5}
	json_object@ loaded = parse_json(text);
	string name = loaded["name"];
	int health = loaded["health"];
	int armor = loaded.get("armor", 0); // There is no armor in the text, so this is 0.
	alert("Loaded", name + " with " + health + " health and " + armor + " armor");
}
```
