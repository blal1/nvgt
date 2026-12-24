# mp_dumps_chain
Serialize the given list of value objects to a msgpack stream and return the complete contents as a string.
```nvgt
string mp_dumps_chain(mp_value@[]& v, bool sort_map_keys = false, bool strict_map_keys = true, uint max_recursion = 100);
```

## Arguments

- `mp_value@[]& v`: An array of value handles representing the values to be serialized.
- `bool sort_map_keys`: Whether the serialized representation of a map should be sorted, with its pairs in the order given by the sorting of its keys. Defaults to false.
- `bool strict_map_keys`: Whether the keys of maps should be constrained to the str and bin types (strict key mode). Defaults to true.
- `uint max_recursion`: The maximum recursion depth, the highest allowed level of nesting of arrays and maps. Defaults to 100.

## Returns
`string`: The msgpack stream formed by writing all of these values in the order given by the passed array.

## Remarks
This function is a shortcut for creating an encoder instance to handle multiple values all known ahead of time. Unlike passing a value of type array to `mp_dumps`, the array here is not serialized as a msgpack array. Rather it operates by calling the temporary encoder's `write_value` method on each array item successively, producing a stream of values. Any null handles in the array will be serialized as the nil value thanks to the encoder's `write_value` method.

See the remarks of the encoder's constructor and `write_value` methods for the other arguments.
