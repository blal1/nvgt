# opFor
Allows a dictionary to be used in a foreach loop.

1. `foreach (auto value : dictionary)`
2. `foreach (auto value, string key : dictionary)`

## Remarks:
The first variable receives the value of each entry, the optional second one its key. The value is of the type dictionaryValue and must be converted to be used, for example with `int(value)` or `cast<my_class>(value)`. The order of the entries is undefined.

Don't add or delete keys inside of the loop. If you need to, loop over the array returned by get_keys instead.

The loop does its work with the methods opForBegin, opForEnd, opForNext, opForValue0 and opForValue1, and an object of the type dictionaryIter that remembers the position. There is normally no reason to use these yourself.

## Example:
```NVGT
void main() {
	dictionary prices = {{"lamp", 30}, {"rope", 12}};
	int total = 0;
	string list;
	foreach (auto price, string item : prices) {
		total += int(price);
		list += item + " ";
	}
	alert("Total", list + "cost " + total);
}
```
