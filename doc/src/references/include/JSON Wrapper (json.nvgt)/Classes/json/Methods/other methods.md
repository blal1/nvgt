# clear, exists, is_array, is_null, is_object, reset, size
These methods tell you what the object contains, or empty it.

* `bool json::exists(const string&in key) const;` returns true if there is a value with this key.
* `bool json::is_array(const string&in key) const;` returns true if the value with this key is an array.
* `bool json::is_object(const string&in key) const;` returns true if the value with this key is another object.
* `bool json::is_null(const string&in key) const;` returns true if the value with this key is null.
* `uint json::size() const;` returns the number of keys, without those in nested objects.
* `void json::clear();` removes all keys.
* `void json::reset();` replaces the data with a new, empty object. Use this rather than clear() if the `data` property is also used elsewhere and must keep its contents.

## Remarks:
These methods only look at the top level. They don't accept paths, so `exists("player.name")` looks for a key with a dot in its name. To check for a nested value, see whether the call operator returns null, as in `if (@world("player.name") != null)`.

## Example:
```NVGT
#include "json.nvgt"

void main() {
	json world;
	world.loads("""{"player": {"name": "Alex"}, "maps": ["forest", "cave"]}""");
	alert("World", "Keys: " + world.size() + ", maps is an array: " + world.is_array("maps") + ", has a score: " + world.exists("score"));
}
```
