# get
Get a value from the JSON object with an optional default.

`var@ json_object::get(const string&in key, var@ default_value = null) const;`

## Arguments:
* const string&in key: the key to look up.
* var@ default_value: the value to return if the key is not found (default: null).

## Returns:
var@: a handle to the value, or the default value if the key doesn't exist.

## Remarks:
Unlike using the index operator directly, get() allows you to specify a default value to return when a key is not present. This can simplify code that handles optional JSON fields.

## Example:
```nvgt
void main() {
	json_object@ config = parse_json("""{"name": "MyApp", "version": "1.0"}""");
	var@ name = config.get("name", "Unknown");
	var@ author = config.get("author", "Anonymous");
	alert("Name", string(name)); // MyApp
	alert("Author", string(author)); // Anonymous (default, key not in object)
}
```
