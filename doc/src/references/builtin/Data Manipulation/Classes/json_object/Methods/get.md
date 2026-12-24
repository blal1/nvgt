# get
Get a value from the JSON object with an optional default.

`var@ json_object::get(const string&in key, var@ default_value = null) const;`

## Arguments:
* const string&in key: the key to look up.
* var@ default_value = null: the value to return if the key is not found (default: null).

## Returns:
var@: a handle to the value, or the default value if the key doesn't exist.

## Remarks:
Without a default value, null is returned for a missing key, while the index operator returns an empty var. The default value is what makes this function useful: reading an optional setting takes a single line, without any risk of exception.

The default is only used if the key is missing. If the key is there with a value of another type than you expect, converting it can still throw an exception.

## Example:
```NVGT
void main() {
	json_object@ config = parse_json("""{"name": "MyApp", "version": "1.0"}""");
	var@ name = config.get("name", "Unknown");
	var@ author = config.get("author", "Anonymous");
	alert("Name", string(name)); // MyApp
	alert("Author", string(author)); // Anonymous (default, key not in object)
}
```
