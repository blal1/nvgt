# sort
Sorts an array by using a function that you supply.

`void array::sort(array::less&in callback, uint startAt = 0, uint count = uint(-1));`

## Arguments:
* array::less&in callback: the function that compares two items.
* uint startAt = 0: the index of the first item to sort.
* uint count = uint(-1): the number of items to sort. By default, or if the number is too high, everything up to the end is sorted.

## Remarks:
The callback must have this signature, where T is the type of the items:

`bool less(const T&in a, const T&in b);`

It returns true if a belongs before b, and false otherwise, also if both are equal. Usually it is written directly in the call as an anonymous function. Then the types of the parameters can be left out. If you write a normal function instead, its parameters must be declared exactly as shown.

Items that are equal keep their order.

If startAt is not a valid index, an index out of bounds exception is thrown, unless count is less than 2. Adding or removing items inside of the callback throws an exception, as does doing so in the opCmp or opEquals method of an item while the array is sorted or searched.

For classes that always sort in the same way, an opCmp method together with sort_ascending is more convenient.

## Example:
```NVGT
class enemy {
	string name;
	int health;
	enemy(string name, int health) {
		this.name = name;
		this.health = health;
	}
}

void main() {
	enemy@[] enemies = {enemy("Bat", 5), enemy("Troll", 80), enemy("Rat", 10)};
	enemies.sort(function(a, b) { return a.health > b.health; }); // The strongest first.
	string text;
	foreach (enemy@ e : enemies) text += e.name + " ";
	alert("Enemies", text); // Troll Rat Bat
}
```
