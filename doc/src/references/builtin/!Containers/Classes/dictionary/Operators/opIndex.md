# opIndex
Set or retrieve a value of a dictionary by its key, with square brackets.

1. `dictionaryValue& dictionary::opIndex(const string&in key);`
2. `const dictionaryValue& dictionary::opIndex(const string&in key) const;`

## Arguments:
* const string&in key: the key to use.

## Returns:
dictionaryValue&: the entry. A value of any type can be assigned to it, and it can be converted to the type you need.

## Remarks:
In the first version, a key that doesn't exist is created with an empty value, even if you only wanted to read it. Converted to a number, the empty value is 0. Use the exists or get methods when you aren't sure that a key exists. On a const dictionary, nothing can be created, and a missing key throws the exception "Invalid access to non-existing value".

Reading requires that you state the type:

* `int(d["key"])`, `double(d["key"])`, `bool(d["key"])` or `string(d["key"])` for values
* `cast<my_class>(d["key"])` for objects, which gives null if the object is of another type

To store a handle instead of a copy of an object, write `@d["key"] = object;`.

## Example:
```NVGT
void main() {
	dictionary d;
	d["name"] = "Hero";
	d["health"] = 100;
	d["health"] = int(d["health"]) - 30;
	alert(string(d["name"]), int(d["health"])); // 70
	alert("Does mana exist?", d.exists("mana")); // false
	int mana = int(d["mana"]); // 0
	alert("And now?", d.exists("mana")); // true, because it was read.
}
```
