# serialize
Turns the whole dictionary into a string that can be stored in a file or sent over a network.

`string dictionary::serialize();`

## Returns:
string: the serialized dictionary, or an empty string if the dictionary is empty.

## Remarks:
Use the global function deserialize to turn the string back into a dictionary. The string contains binary data, so when you write it to a file yourself, open the file in binary mode. The functions file_put_contents and file_get_contents can be used without any special care.

These types can be serialized: numbers, booleans, enums, strings, vectors, dictionaries, arrays of supported types, json_object, json_array, name_value_collection, and objects of your own classes in one of these two cases:
* The class implements the auto_serializable interface. NVGT then saves all of its properties, see there.
* The class has a constructor that takes a dictionary, which restores an object, and a method `dictionary@ opCast()`, which returns its data. With this, you decide what is saved. Two handles to the same object become two objects.

See the Serialization Tutorial for both.

Values of any other type are left out without an error. If something is missing after loading, this is the first thing to check.

Dictionaries, arrays and objects can be up to 127 levels deep. Anything deeper is left out, and so is an object that contains itself, at the point where it would repeat. These limits don't apply if the dictionary contains an object with the auto_serializable interface. If one of the elements of an array can't be serialized for any of these reasons, the whole array is left out.

The format is different from the one used by BGT, so files written by BGT games can't be read with it. The data is neither compressed nor encrypted.

## Example:
```NVGT
void main() {
	dictionary game;
	game["level"] = 4;
	game["name"] = "Hero";
	game["items"] = string[] = {"sword", "lamp"};
	string data = game.serialize();

	dictionary@ loaded = deserialize(data);
	string[]@ items;
	int level;
	if (loaded.get("level", level) and loaded.get("items", @items)) {
		alert("Level " + level, join(items, ", "));
	}
}
```
