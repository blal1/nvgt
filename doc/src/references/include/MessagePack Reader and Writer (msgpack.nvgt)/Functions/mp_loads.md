# mp_loads
Deserialize a value from a string containing a complete representation of a single value.
```nvgt
mp_value@ mp_loads(const string&in data, bool strict_map_keys = true, uint max_recursion = 100);
```

## Arguments

- `string data`: The msgpack representation of the value you wish to deserialize.
- `bool strict_map_keys`: whether all map keys should be further constrained to be of the str or bin types (strict key mode). Defaults to true.
- `uint max_recursion`: The maximum recursion depth, the highest allowed level of nesting of arrays and maps. Defaults to 100.

## Returns
`mp_value@`: A loaded value object if deserialization was successful, or null if an error occurred.

## Remarks
This function is a shortcut for creating a decoder to deserialize a single value. The returned value will be null if any state other than **MPDS_READ** occurs in the temporary decoder after calling `try_read_value`, including if any exception is thrown. Any thrown exception will be swallowed by this function and does not propagate to the caller. If the passed string contains more than one serialized value, only the first will be returned, and the rest will be silently discarded. See `mp_loads_chain` for a function for such a case.

See the remarks for the decoder's constructor for the other arguments.
