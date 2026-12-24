# json
Holds a JSON object and provides methods to load, change and save it.

1. `json();`
2. `json(var@ v);`

## Arguments (2):
* var@ v: a value that contains a `json_object`, such as one that you got from another json object. If it contains anything else, the new object is empty.

## Properties:
* json_object data: the wrapped object. Use it if you need a feature of `json_object` that this class doesn't have.

## Remarks:
The top level of the data must be a JSON object, which is text in braces. Text that contains only an array can't be loaded with this class, use the built-in `parse_json()` for that.

## Example:
```NVGT
#include "json.nvgt"

void main() {
	json world;
	world.loads("""{"player": {"name": "Alex", "items": ["rope", "lantern"]}}""");
	json player(world["player"]); // Wrap a part of the data to work with it.
	alert("Player", string(player["name"]) + " has " + string(world("player.items[1]")));
}
```
