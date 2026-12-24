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

To wrap a part of the data, pass the result of `get()` or of the call operator to the second constructor. `json player(world["player"])` does not compile, because the index operator can't be used directly in this place.

The new object is a copy. Setting a key in it doesn't change the data it was taken from, so store it again with `set()` when you have finished, as in `world.set("player", player)`.

## Example:
```NVGT
#include "json.nvgt"

void main() {
	json world;
	world.loads("""{"player": {"name": "Alex", "items": ["rope", "lantern"]}}""");
	json player(world.get("player")); // Wrap a part of the data to work with it.
	alert("Player", string(player["name"]) + " has " + string(world("player.items[1]")));
}
```
