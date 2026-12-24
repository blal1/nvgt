# mp_encoder
An mp_encoder takes input values, in the form of mp_value objects, and serializes them into a msgpack stream.  
Note that unlike the decoder, the operation of an encoder is much simpler, due to the multiple steps of encoding and recursion being handled internally by the encoder itself, and the absence of the possibility of incomplete data.

## Constructor
Create an encoder ready for use, with optionally specified constraints.
```nvgt
mp_encoder(bool strict_map_keys = true, uint max_recursion = 100);
```

### Arguments

- `bool strict_map_keys`: Whether the keys of maps should be constrained to the str and bin types (strict key mode). Defaults to true.
- `uint max_recursion`: The maximum recursion depth, the highest allowed level of nesting of arrays and maps. Defaults to 100.

### Remarks
If strict key mode is enabled (the default), the encoder will throw the invalid key exception if you attempt to encode a map with any key types other than str and bin. If it is disabled, the encoder will accept all types except those of array, map and ext for map keys.

The maximum recursion depth limits the number of recursive encode calls for arrays and maps, which may be arbitrarily nested according to msgpack. As these are handled by making use of recursion on the NVGT side, too much nesting could lead to dramatically increased memory usage, performance degradation, or the worst case, a stack overflow error in NVGT when recursive function calls go too deep. This limit allows you to bail out at a sane level of nesting before that happens, and the default of 100 should be more than anyone needs. You may set it even lower or higher for your own use cases and constraints.  
For the case of encoding, the maximum recursion level is also a way to prevent an infinite loop, runaway memory usage, and stack overflow if a deliberate cycle is created in the data to be encoded, as the encoder does not keep track of all parent values it has encoded in the child calls. Msgpack data should always be acyclic, as the msgpack format defines no mechanism by which cycles could even be introduced much less represented.

The maximum recursion level and strict key mode can only be set during object creation and are used for the lifetime of any encoder object. If you wish to operate under a different set of constraints, you will have to create another encoder object.

## Methods
### write_value
Serializes a bare value.
```nvgt
void write_value(mp_value@ v, bool sort_map_keys = false);
```

#### Arguments

- `mp_value@ v`: The bare value to be serialized.
- `bool sort_map_keys`: Whether the serialized representation of a map should be sorted, with its pairs in the order given by the sorting of its keys. Defaults to false.

#### Remarks
As with `mp_map.set`, a null handle will be automatically converted to the nil value. See the remarks for `mp_map.get_pairs()` on the sorting used.

If the maximum recursion depth is exceeded while encoding, **MP_RECURSION_LIMIT_EXCEPTION** will be thrown.  
If strict key mode is enabled and a map is encountered with a key type other than str or bin, the exception **MP_INVALID_KEY_TYPE_EXCEPTION** will be thrown.

This method handles any recursion present in values that hold maps or arrays, but has no facilities for detecting cycles. Any cycles will result in either a stack overflow or the recursion limit exceeded exception being thrown.

If any exception is thrown from this or any of the other writing functions, the content of the internal stream is undefined, and is likely to contain partial data. Any fully written values from prior calls can be recovered, but especially in the case of recursion limit exceeded, recovery is likely unfeasible for the partial value written with this call.

### write
Serialize a value to the stream, automatically guessing what type to serialize.
```nvgt
void write(? v);
void write(const string&in v, bool is_bin = false);
```

#### Arguments

- `? v`: An argument of type `bool`, `float`, `double`, `string`, `(u)int8/16/32/64`, `mp_value@[]`, `mp_map`, or `mp_ext`. This is the value to be serialized.
- `bool is_bin`: true to store a string as the binary (bin) type rather than as text. Defaults to false.

#### Remarks
This method guesses the type via a full set of overloads, just as `mp_map.set` does, and internally calls `write_value(@mp_value(v))`.

### Explicit Writers (write_*)
Write methods with named types, rather than mere deduction based on their argument.

1. `void write_nil();` (1)
2. `void write_array(mp_value@[]& v, bool sort_map_keys = false);` (2)
3. `void write_map(mp_map& v, bool sort_map_keys = false);` (2)
4. `void write_ext(mp_ext& v);` (2) or `void write_ext(int8 ext_type, const string&in ext_data);`
5. `void write_string(const string&in v);` (3)
6. `void write_bin(const string&in v);` (4)
7. `void write_bool(bool v);`
8. `void write_float(float v);`
9. `void write_double(double v);`
10. `void write_uint8(uint8 v);` (5)
11. `void write_int8(int8 v);` (5)
12. `void write_uint16(uint16 v);` (5)
13. `void write_int16(int16 v);` (5)
14. `void write_uint32(uint32 v);` or `void write_uint(uint v)` (5)
15. `void write_int32(int32 v);` or `void write_int(int v);` (5)
16. `void write_uint64(uint64 v);` (5)
17. `void write_int64(int64 v);` (5)

#### Notes

1. Only write method that takes no value argument, as it simply writes a nil value. Equivalent to `mp_encoder.write_value(null);` which itself is equivalent to `mp_encoder.write_value(mp_value());`. Provided to be more explicit and easier to read.
2. As with value constructors, required to be a reference so you cannot pass null. Mutation tracking is not valid beyond this point, once the data is encoded it will not change. Any further mutations to the object will result in the object and the data serialized from it being out of sync. Exceptions thrown by these calls are likely to have left partial data in the buffer, constituting an invalid msgpack stream.
3. Stores value as the text (str) type.
4. Stores value as the binary (bin) type. Equivalent to `write_value(mp_value(v, true));`. Provided to be more explicit and easier to read.
5. Unlike the overloaded write method, which will take your variable type as-is and convert based on that, these methods will coerce your variable to the type of the argument and work based on that. The same size and sign conversions apply.

#### Remarks
These methods are for writing types explicitly rather than using the automatic conversion presented by the regular overloaded write method, and without requiring you to use the bare value method. As with the overloaded write method, they internally map to calling `write_value(@mp_value(v))`.

### read
Reads some number of bytes from the internal stream that data is written to.
```nvgt
string read(uint count = 0);
```

#### Arguments

- `uint count`: The number of bytes to read from the stream, or 0 for all bytes available, just as in datastream.

#### Returns
`string`: The data written to the internal stream of the requested size or lower, or the empty string if no more data is available.

#### Remarks
This method maps directly to the read method on the internal datastream, and thus will behave exactly as that one does, with newly written data appearing at the end. It is provided, with the count included, for easy chunking, by merely reading in the requested chunk size.

### flush
Flushes all remaining data from the encoder's internal buffer and empties it.
```nvgt
string flush();
```

#### Returns
`string`: Any remaining data in the internal buffer

#### Remarks
This is not exactly the same as calling read(0), though it does that too and returns that. Instead, after doing that, it closes and re-initializes the internal stream, so that its buffer is empty again. Just like with `mp_decoder.reset`, it is advised you do this after working with each stream burst, or else you may leak memory.

### Other Methods On The Underlying Stream
In addition to read, these methods are defined which map directly to identical calls on the underlying stream, so see the datastream documentation for details on their usage.

- `bool rseek(uint64);`
- `bool rseek_end(uint64 = 0);`
- `bool rseek_relative(int64);`

## Properties
The following properties are defined which map directly to the underlying stream of an encoder.

- `uint64 available;`
- `bool good;`
- `bool bad;`
- `bool fail;`
- `bool eof;`
- `int64 rpos;`
- `int64 wpos;`

## Example
```NVGT
#include "msgpack.nvgt"

void main() {
	mp_encoder encoder;
	encoder.write("score");
	encoder.write(1500);
	mp_value@[] items = {mp_value(10), mp_value("bonus"), mp_value(true)};
	encoder.write_array(items);
	string data = encoder.flush();
	mp_value@[]@ values = mp_loads_chain(data);
	alert("Encoder", data.length() + " bytes with " + values.length() + " values. The first one is " + values[0].get_string() + ".");
}
```
