# mp_loads_chain
Deserialize a stream of values from a string containing any number of complete serialized values.
```nvgt
mp_value@[]@ mp_loads_chain(const string&in data, bool strict_map_keys = true, uint max_recursion = 100);
```

## Arguments

- `string data`: The msgpack representation of the stream of values you wish to deserialize.
- `bool strict_map_keys`: whether all map keys should be further constrained to be of the str or bin types (strict key mode). Defaults to true.
- `uint max_recursion`: The maximum recursion depth, the highest allowed level of nesting of arrays and maps. Defaults to 100.

## Returns
`mp_value@[]@`: A handle to an array containing all values that were able to be deserialized successfully.

## Remarks
This function is a shortcut for creating a decoder to deserialize a stream of values, if you know for a fact that you have the complete stream available at once. It will repeatedly call `try_read_value` and `get_value` on the temporary decoder as long as the states will let it, and will return upon the first error or other state transition it encounters. Any incomplete values (ones that result in **MPDS_MORE_DATA**) will cause the function to stop immediately, as will the invalid state and any exceptions thrown. When it returns, the list of values obtained up to that point will be returned, or an empty array if not even one value could be deserialized successfully. Any exceptions are swallowed by this function and do not propagate to the caller, and the returned array will never be null.

See the remarks for the decoder's constructor for the other arguments.
