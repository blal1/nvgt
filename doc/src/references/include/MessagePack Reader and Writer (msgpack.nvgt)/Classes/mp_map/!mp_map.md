# mp_map
A map object is similar to a dictionary in function, and is required in order to serialize a key/value store into msgpack, as you cannot encode bare dictionaries.

Note that, unlike NVGT dictionaries, a msgpack map can have multiple types of objects for its keys. All non-string keys are coerced to strings using the string conversion provided by the value object, to allow you to still use strings when getting. If you want to add values with text(str) keys to a map you can use the set methods that take a string key. If you wish to use any other key type, including bin, you must use the `set_pair` method explicitly.

The map object attempts as best it can to mirror the dictionary API (including method aliases provided by NVGT) as well as having automatic type-choosing set and get methods for different types of objects (represented by '?' for argument types). But in order to grant full functionality it also provides extra methods. For simplicity, methods taken directly from the dictionary API will not have their own documentation written out fully, instead they will be listed below under dictionary equivalents. Consult the NVGT dictionary documentation for behaviors of such methods.

## Methods
### Dictionary Equivalents

- `bool exists(const string&in key);`
- `bool delete(const string&in key);` and `void erase(const string&in key);`
- `void delete_all();` and `void clear();`
- `uint get_size();` and `uint size();`
- `bool is_empty();` and `bool empty();`
- `string[]@ get_keys();`
- `bool get(const string&in key, ? &out val);`
- `void set(const string&in key, ? val);`

#### Remarks
The '?' argument type used in **get** and **set** is not truly capable of supporting any type of object, as dictionary is. Instead, it is constrained to the types of objects that value objects can hold. That is `bool`, `float`, `double`, `string`, `(u)int8/16/32/64`, `mp_value@[]`, `mp_map`, and `mp_ext`.  
Furthermore, when getting to the array, map and ext types, the type to store the result in MUST be a handle, and should be passed to the get function including the `@`. That is something like the following.
```nvgt
// assume we have some map called m, containing another map under the key submap. Getting it must be done like this.
mp_map@ submap;
bool s = m.get("submap", @submap);
```

In contrast, as with values, the set method requires a reference to the object in question rather than a handle, so no `@` decoration should be used on its argument. NVGT is capable of converting a handle into a reference, so if you are storing a variable containing one of these with the handle type, passing that variable to the set function should work with no issues, assuming this handle is not null.

Finally, the automatic get methods here will not perform the same string coercion as is done for keys, but require matching types, with the exception that (as with value conversion) you are allowed to get integers to floats, and any integer type can be gotten to any other. If the type does not match no exception will be thrown, the get method will simply return false, just as happens with dictionary.

### Direct Value Get
Get the value type directly from a map, allowing you to do type checking and the like on it.
```nvgt
mp_value@ get(const string&in key);
```

#### Arguments

- `string key`: The key to look up

#### Returns
A handle to a value object if the value exists under that key, or null if it does not.

#### Remarks
If the value is nil, a nil value will be returned. The only case where null will be returned is if the key does not exist.

### Dictionary-style Direct Value Get
Functions like the above method, returning a bare value type, but doing so in a way compatible with the dictionary's get convention.
```nvgt
bool get(const string&in key, mp_value@ &out outval);
```

#### Arguments

- `string key`: The key to look up
- `mp_value@ &out outval`: A value handle where the gotten value should be stored.

#### Returns
True if the get operation was successful, false if it was not.

#### Remarks
This call maps directly to the get method on the underlying dictionary. If it succeeds, the variable you passed will now point to a value object stored within the map. If it does not, the content of that variable is undefined. As with the other handle types, the variable and call must be formed as follows.
```nvgt
// assume map m containing key data
mp_value@ data = null;
bool s = m.get("data", @data);
```

### set_pair
Set a key/value pair directly to a map.
```nvgt
void set_pair(mp_value@ key, mp_value@ v);
```

#### Arguments

- `mp_value@ key`: The key to use, expressed as a bare value.
- `mp_value@ v`: The value to map this key to.

#### Remarks
This method is needed if you wish to use key types other than msgpack's str type, potentially for interoperability. The key is coerced to a string for lookups, but the value you pass will be used directly when serializing. Importantly, if the key cannot be coerced to a string due to it being an array, map or ext type, the type mismatch exception from that string conversion will be thrown out to you. Furthermore, if the string coercion of this key matches that of any key already in the map, that key and value will be silently overwritten.

Null handles are automatically converted to nil values for storage, and this is done before the coercion mentioned above. This means that if you store a null key, to get it back you must call get with "null" as the key.

### get_pairs
Expresses the map as a 2d array of key/value pairs, with optional sorting.
```nvgt
mp_value@[][]@ get_pairs(bool sort_keys = false);
```

#### Arguments

- `bool sort_keys`: Whether the keys should have their coerced strings sorted lexicographically. Defaults to false, which returns them in whatever order the underlying dictionary chooses.

#### Returns
`mp_value@[][]@`: A handle to a 2d array, with each subarray containing two items, the key and the value.

#### Remarks
The key sorting provided here is useful for equality checking and checksums, as dictionaries, and thus maps, are inherently unordered. As it sorts the string representations of keys, there is no guarantee that it will sort the same as some other implementation or language's sorting, which may handle non-string types differently. Modifying this array will not result in any modifications to the map it came from, the handle type is merely intended to avoid extra copying.  
This method is primarily used by equality checking and the encoder, but is documented here as it may be useful to users as well.

### set (with only bare value)
The opposite of the above direct value get functions, uses a string key but lets you set a bare value object as the value.
```nvgt
void set(const string&in key, mp_value@ v);
```

#### Arguments

- `string key`: The key to use
- `mp_value@ v`: The bare value to map this key to.

#### Remarks
As with **set_pair**, a null value handle is automatically converted to the nil value before storage. The key will be stored and serialized as the text (str) type.

### Explicit Setters (set_*)
Set methods with named types, rather than mere deduction based on their second argument.

1. `void set_nil(const string&in key);` (1)
2. `void set_array(const string&in key, mp_value@[] & v);` (2)
3. `void set_map(const string&in key, mp_map& v);` (2)
4. `void set_ext(const string&in key, mp_ext& v);` (2)
5. `void set_string(const string&in key, const string&in v);` (3)
6. `void set_bin(const string&in key, const string&in v);` (4)
7. `void set_bool(const string&in key, bool v);`
8. `void set_float(const string&in key, float v);`
9. `void set_double(const string&in key, double v);`
10. `void set_uint8(const string&in key, uint8 v);` (5)
11. `void set_int8(const string&in key, int8 v);` (5)
12. `void set_uint16(const string&in key, uint16 v);` (5)
13. `void set_int16(const string&in key, int16 v);` (5)
14. `void set_uint32(const string&in key, uint32 v);` or `void set_uint(const string&in key, uint v)` (5)
15. `void set_int32(const string&in key, int32 v);` or `void set_int(const string&in key, int v);` (5)
16. `void set_uint64(const string&in key, uint64 v);` (5)
17. `void set_int64(const string&in key, int64 v);` (5)

#### Notes

1. Only set method that takes no value argument, as it simply maps that key to a nil value. Equivalent to `mp_map.set(key, null);` which itself is equivalent to `mp_map.set(key, @mp_value());`. Provided to be more explicit and easier to read.
2. As with value constructors, required to be a reference so you cannot pass null. Tracking mutations is not guaranteed.
3. Stores value as the text (str) type.
4. Stores value as the binary (bin) type. Equivalent to `mp_map.set(key, @mp_value(v, true));`. Provided to be more explicit and easier to read.
5. Unlike the overloaded set method, which will take your variable type as-is and convert based on that, these methods will coerce your variable to the type of the argument and work based on that. The same size and sign conversions apply.

#### Remarks
These methods are for setting types explicitly rather than using the automatic conversion presented by the regular overloaded set method, and without requiring you to use the bare value methods. That conversion is done internally. They are provided for convenience, and internally map to calling the above set method with a string key and bare value created from the v argument.

### has_key
Checks if the map contains the given key, with a stronger equality guarantee on the key.
```nvgt
bool has_key(mp_value@ key);
```

#### Arguments

- `mp_value@ key`: The key to look up

#### Returns
`bool`: True if this key is in the map, false otherwise.

#### Remarks
This method functions similarly to `exists`, but whereas `exists` will return true if the given string key is found in the map, `has_key` will only return true if the key found under that string coercion is equal to the passed key. Thus it may return false where `exists` would return true, because the raw values do not agree. This method is useful for validation and to detect string collisions.

## Supported Operations
Map objects support equality comparison (`==`), which compares recursively by contents. Importantly this applies to the bare types of keys as well, not their string coercion. Two maps will only compare equal if every detail of their keys and values agree.
