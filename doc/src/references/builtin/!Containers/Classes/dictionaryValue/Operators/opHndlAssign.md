# opHndlAssign
Store a handle to an object, by writing an @ before the value that you assign to.

1. `dictionaryValue& dictionaryValue::opHndlAssign(const ?&in value);`
2. `dictionaryValue& dictionaryValue::opHndlAssign(const dictionaryValue&in other);`

## Arguments:
* const ?&in value (1): the handle to store, or null.
* const dictionaryValue&in other (2): another dictionaryValue, whose content is taken over.

## Returns:
dictionaryValue&: this value.

## Remarks:
After this, the dictionary refers to the same object as the handle, and keeps it alive. Without the @, it would receive a copy of the object.

## Example:
```NVGT
class player {
	int health = 100;
}

void main() {
	player hero;
	dictionary data;
	data["copy"] = hero;
	@data["original"] = hero;
	hero.health = 30;
	alert("Health", cast<player>(data["copy"]).health + " and " + cast<player>(data["original"]).health); // 100 and 30
}
```
