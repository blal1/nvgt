# mset
Set multiple keys to multiple values.

```nvgt
bool redis_client::mset(string[]@ key_value_pairs);
bool redis_client::mset(dictionary@ key_value_dict);
```

## Arguments (array overload):
* string[]@ key_value_pairs: an array where elements alternate between keys and values (key1, value1, key2, value2, ...).

## Arguments (dictionary overload):
* dictionary@ key_value_dict: a dictionary mapping keys to values.

## Returns:
bool: true if successful, false otherwise.

## Example:
```nvgt
// Using array
string[] pairs = {"key1", "value1", "key2", "value2"};
r.mset(pairs);
// Using dictionary
dictionary d;
d.set("key3", "value3");
d.set("key4", "value4");
r.mset(d);
```
