# dgetsl
Get a string array out of a dictionary.

`string[] dgetsl(dictionary@ the_dictionary, const string&in key, string[] def = {});`

## Arguments:
* dictionary@ the_dictionary: a handle to the dictionary to get the value from.
* const string&in key: the key of the value to look up.
* string[] def = {}: the value to return if the key wasn't found.

## Returns:
string[]: a copy of the array stored under the particular key, or the default value if the key wasn't found or the dictionary is null. If the key holds something other than a string array, an empty array is returned.

## Example:
```NVGT
#include "dget.nvgt"

void main() {
	string[] items = {"rope", "lantern"};
	dictionary player;
	player.set("inventory", items);
	alert("Inventory", join(dgetsl(player, "inventory"), ", "));
}
```
