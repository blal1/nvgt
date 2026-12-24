# set
Stores a value under a given key.

1. `void dictionary::set(const string&in key, const ?&in value);`
2. `void dictionary::set(const string&in key, const int64&in value);`
3. `void dictionary::set(const string&in key, const double&in value);`

## Arguments:
* const string&in key: the key to use.
* value: the value to store.

## Remarks:
If the key already exists, its value is replaced, even if it had another type.

An object is copied. To store a handle to it instead, put an @ before it.

## Example:
```NVGT
class player {
	int health = 100;
}

void main() {
	player hero;
	dictionary data;
	data.set("lives", 3);
	data.set("copy", hero);
	data.set("original", @hero);
	hero.health = 50;
	alert("Copy", cast<player>(data["copy"]).health); // 100
	alert("Original", cast<player>(data["original"]).health); // 50
}
```
