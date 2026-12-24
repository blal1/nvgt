# opAssign
Copy all entries of another dictionary into this one, using the = operator.

`dictionary& dictionary::opAssign(const dictionary&in other);`

## Arguments:
* const dictionary&in other: the dictionary to copy.

## Returns:
dictionary&: this dictionary.

## Remarks:
All entries that this dictionary had before are deleted. Objects in the other dictionary are copied, but a stored handle still refers to the same object as before.

To make a handle refer to another dictionary without copying anything, write `@a = b;`.

## Example:
```NVGT
void main() {
	dictionary defaults = {{"volume", 80}, {"speed", 5}};
	dictionary settings;
	settings = defaults;
	settings["volume"] = 50; // Only changes the copy.
	alert("Volume", "Default " + int(defaults["volume"]) + ", current " + int(settings["volume"])); // Default 80, current 50
}
```
