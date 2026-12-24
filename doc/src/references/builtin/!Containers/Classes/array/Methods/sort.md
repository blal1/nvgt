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

Items that are equal keep their order. So to sort by health, and by name where the health is the same, first sort by name, then by health.

If startAt is not a valid index, an index out of bounds exception is thrown, unless count is less than 2. While the callback runs, the array can't be made longer or shorter. An attempt throws an exception.

If the callback throws an exception, you don't get to know, because it is ignored, and the method goes on as if false had been returned. Catch exceptions in the callback itself if you need to find an error in it.

Numbers and strings are sorted faster by sort_ascending and sort_descending, since these don't have to call a function of your script.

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
