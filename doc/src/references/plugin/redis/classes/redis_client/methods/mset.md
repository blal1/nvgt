# mset
Set multiple keys to multiple values.

1. `bool redis_client::mset(string[]@ key_value_pairs);`
2. `bool redis_client::mset(dictionary@ key_value_dict);`

## Arguments:
* string[]@ key_value_pairs (1): an array where elements alternate between keys and values (key1, value1, key2, value2, ...).
* dictionary@ key_value_dict (2): a dictionary mapping keys to values, all of which must be strings.

## Returns:
bool: true if successful, false otherwise.

## Remarks:
A value in the dictionary that isn't a string, such as a number, is stored as an empty string. Convert such values to strings first.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	// Using array
	string[] pairs = {"key1", "value1", "key2", "value2"};
	r.mset(pairs);
	// Using dictionary
	dictionary d;
	d.set("key3", "value3");
	d.set("key4", "value4");
	r.mset(d);
	r.disconnect();
}
```
