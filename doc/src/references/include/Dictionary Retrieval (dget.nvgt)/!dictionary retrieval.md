# Dictionary retrieval functions
To read a value from a dictionary, you normally declare a variable, pass it to the `get` method, and check whether that method returned true. The functions of this include do the same in a single call, and let you choose the value to use if the key doesn't exist:

* dgetb gets a boolean.
* dgetn gets a number.
* dgets gets a string.
* dgetsl gets an array of strings.

They all accept a null dictionary, in which case they return the default value.

## Example
```NVGT
#include "dget.nvgt"

void main() {
	dictionary player = {{"name", "Alex"}, {"health", 80}, {"poisoned", true}};
	string status = dgets(player, "name", "Someone") + " has " + dgetn(player, "health", 100) + " health";
	if (dgetb(player, "poisoned")) status += " and is poisoned";
	status += ". Gold: " + dgetn(player, "gold", 0);
	alert("Status", status);
}
```
