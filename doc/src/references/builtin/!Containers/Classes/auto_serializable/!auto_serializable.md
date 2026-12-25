# auto_serializable
An interface that tells NVGT to save and load the objects of a class by itself.

It has no methods. Add it to the declaration of a class, and objects of this class can be put in a dictionary and serialized with dictionary::serialize(). The global function deserialize() creates them again.

## Remarks:
All properties are saved, including private ones and those that the class inherits. A class that derives from one with this interface has it too. Properties can have these types:
* numbers, booleans, enums, strings and vectors.
* objects of classes that implement this interface, and handles to them.
* arrays and dictionaries that contain any of these, and handles to them.
* json_object, json_array, name_value_collection and the classes that are converted to a dictionary as the serialize method describes.

Properties of any other type, such as a sound, a timer or a handle to a function, are not saved. After loading, they have the value that the constructor gave them. A handle to an object of a class without this interface is treated in the same way, even if the type of the handle has it.

If several handles refer to the same object, array or dictionary, there is still only one after loading and they all refer to it. This also works for an element of an array, for example the selected item of an inventory. Objects can refer to each other in a circle, and a chain of objects can have any length. A handle to a class that derives from the type of the handle gives an object of the derived class.

When an object is loaded, NVGT first calls the constructor without arguments, and then sets the properties that are in the data. If the class has no such constructor, none is called, so properties that aren't in the data are 0, empty or null. Other objects may not have their values yet while a constructor runs. If a constructor fails with an exception, the object is missing in the result.

You can change the class after data was saved. Properties are found by their names: new ones keep the value from the constructor, and those that no longer exist are ignored. A number can become another type of number, and an object can become a handle to an object. If any other type has changed, the property isn't loaded. If a class was renamed or doesn't implement the interface any more, its objects are lost, except those stored directly in a property or array whose new class has the interface.

The data can only create objects of classes with this interface or with the conversion to a dictionary, whatever a player has changed in the file. However, all of their properties can have any value of the right type, so check those that must be in a certain range, such as the index of an array.

If a class has the interface and also the conversion to a dictionary, the conversion is used. If you remove the conversion later, old data can still be loaded, with the keys of the dictionary as names of the properties.

Dictionaries that contain such objects can't be read by versions of NVGT that don't have this interface.

## Example:
```NVGT
class item : auto_serializable {
	string name;
	int amount = 1;
	item() {}
	item(const string&in name) { this.name = name; }
}
class player : auto_serializable {
	private int health = 100;
	item[] inventory;
	item@ selected;
	void hurt(int amount) { health -= amount; }
	string describe() { return health + " health, " + inventory.length() + " items, holding the " + selected.name; }
}

void main() {
	player p;
	p.inventory.insert_last(item("lamp"));
	p.inventory.insert_last(item("sword"));
	@p.selected = p.inventory[1];
	p.hurt(20);

	dictionary data;
	@data["player"] = p;
	dictionary@ loaded = deserialize(data.serialize());
	player@ copy;
	if (loaded.get("player", @copy)) alert("Loaded", copy.describe()); // 80 health, 2 items, holding the sword
}
```
