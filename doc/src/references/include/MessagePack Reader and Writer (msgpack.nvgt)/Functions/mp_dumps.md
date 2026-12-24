# mp_dumps
Serialize the given value object to a string and return it in one step.
```nvgt
string mp_dumps(mp_value@ v, bool sort_map_keys = false, bool strict_map_keys=true, uint max_recursion = 100);
```

## Arguments

- `mp_value@ v`: The value to serialize.
- `bool sort_map_keys`: Whether the serialized representation of a map should be sorted, with its pairs in the order given by the sorting of its keys. Defaults to false.
- `bool strict_map_keys`: Whether the keys of maps should be constrained to the str and bin types (strict key mode). Defaults to true.
- `uint max_recursion`: The maximum recursion depth, the highest allowed level of nesting of arrays and maps. Defaults to 100.

## Returns
`string`: The serialized representation of the given value.

## Remarks
This function is a shortcut for creating an encoder instance to handle a single value. If you wish, the output of successive calls of this function may be concatenated to form a valid msgpack stream, but see `mp_dumps_chain` for a more efficient way of doing that. The null handle will be serialized as the nil value thanks to the encoder's `write_value` method.

See the remarks of the encoder's constructor and `write_value` methods for the other arguments.
