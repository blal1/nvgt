# dictionary
This container stores any number of values of almost any type, each under a unique name called the key, which is a string.

1. `dictionary();`
2. `dictionary d = {{"key1", value1}, {"key2", value2}};`

## Remarks:
A dictionary is the right choice when you want to look something up by its name: the price of an item, the settings of a game, or the sound that belongs to a surface. It finds a value quickly even if there are thousands of keys, while in an array you would have to compare one item after the other. Internally it is a [hash table](https://en.wikipedia.org/wiki/Hash_table).

Keys are case-sensitive: "Sword" and "sword" are two different keys. The values can be numbers, booleans, strings, enums, objects and handles, mixed as you like.

There are two ways of storing and reading a value:

* `d.set("health", 100);` and `d.get("health", variable);`. The get method returns false if the key doesn't exist or if the value can't be stored in the variable. `d.get("health", variable, 50);` sets the variable to 50 in these cases.
* `d["health"] = 100;` and `int(d["health"])`. This is shorter, but only suitable for reading when you know that the key exists, because reading a missing key in this way creates it.

When you store an object, the dictionary keeps a copy of it. Put an @ before the object to store a handle to the original: `@d["player"] = hero;` or `d.set("player", @hero);`. To read it, use `cast<player>(d["player"])` or `d.get("player", @hero)`.

Dictionaries are unordered. Neither get_keys nor a foreach loop is guaranteed to deliver the keys in the order in which you added them. If the order matters, sort the array returned by get_keys, or keep an additional array with the keys.

Assigning a dictionary to another one copies all entries. Use a handle, `dictionary@`, to refer to the same one.

## Example:
```NVGT
void main() {
	dictionary player = {{"name", "Hero"}, {"health", 100}};
	player["gold"] = 25;
	int health;
	if (player.get("health", health)) alert("Health", health);
	alert("Name", string(player["name"]));
	string text;
	foreach (auto value, string key : player) text += key + " ";
	alert(player.size() + " entries", text);
}
```
