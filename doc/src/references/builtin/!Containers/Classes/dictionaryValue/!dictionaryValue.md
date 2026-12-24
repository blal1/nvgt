# dictionaryValue
Holds one value of almost any type. It is what you get when you access an entry of a dictionary with square brackets, or in a foreach loop.

`dictionaryValue();`

## Remarks:
You will rarely declare a variable of this type yourself. It is useful for keeping a value from a dictionary for a moment without knowing its type. For storing values of unknown types on purpose, the any class is more common, since it can tell you whether a value could be retrieved.

A new dictionaryValue is empty. An empty value becomes 0, false or an empty string when it is converted.

There is no method that tells you the type of the value. Its operators are described on the next pages: opAssign stores a value, opHndlAssign stores a handle, and opConv reads it.

## Example:
```NVGT
void main() {
	dictionary player = {{"name", "Hero"}, {"health", 100}};
	dictionaryValue v = player["health"];
	alert("Health", int(v)); // 100
	v = "something else"; // Only changes this copy, not the dictionary.
	alert("Now", string(v) + ", " + int(player["health"])); // something else, 100
}
```
