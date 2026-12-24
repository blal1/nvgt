# mp_decoder
An mp_decoder object reads data from a msgpack stream and yields deserialized values obtained from that data in the form of value objects.  
Note that decoding is a multi-step process due to the fact that msgpack streams can be formed of concatenated msgpack streams, as well as the nature of a streaming format where not all data may be available upon initialization of the decoder.

## Constructor
Create a decoder ready for use, with optional initial data to pass right away.
```nvgt
mp_decoder(const string&in initial = "", bool fixed_length = false, bool strict_map_keys = true, uint max_recursion = 100);
```

### Arguments

- `string initial`: The initial data to pass to the decoder, the beginning of the stream you wish to decode. This will be fed to its internal buffer just as if you had initialized it empty and then pushed this block. Defaults to empty, no initial data available.
- `bool fixed_length`: Whether the decoder should operate in fixed-length mode. Defaults to false.
- `bool strict_map_keys`: Whether the decoder should further constrain all map keys to be of the str or bin types (strict key mode). Defaults to true.
- `uint max_recursion`: The maximum recursion depth, the highest allowed level of nesting of arrays and maps. Defaults to 100.

### Remarks
In fixed-length mode, the decoder will assume that the provided initial data is the totality of the stream that should be decoded, and further pushing is disallowed. It will also automatically transition to the **MPDS_END_DATA** state upon reading the final value in the stream, even before `read_format()` is called.

If strict key mode is enabled (the default), the decoder will throw the invalid key exception if it encounters any key types other than str and bin. If it is disabled, the decoder will accept all types except those of array, map and ext for map keys.
These key types are preserved in the map object and can be re-serialized just as they are, but internal coercion to strings for lookups and storage runs the risk of a collision with some other key represented the same way, and exactly which value is preserved at that point is entirely dependent on the undefined ordering of a map.  
Note that this collision can still occur in strict key mode if a key of type str and another of type bin have the exact same contents, but it is hoped that this is much less likely to occur in any sane usage.

The maximum recursion depth limits the number of recursive decoders created to handle reading arrays and maps, which may be arbitrarily nested according to msgpack. As these are handled by making use of recursion on the NVGT side, too much nesting could lead to dramatically increased memory usage, performance degradation, or the worst case, a stack overflow error in NVGT when recursive function calls go too deep. This limit allows you to bail out at a sane level of nesting before that happens, and the default of 100 should be more than anyone needs. You may set it even lower or higher for your own use cases and constraints.

The maximum recursion level and strict key mode can only be set during object creation, meaning they are not valid arguments to the reset method. They are used for the lifetime of any decoder object. If you wish to operate under a different set of constraints, you will have to create another decoder object.

## Methods
### reset
Reset the decoder state and clear all internal buffers, preparing it as new.
```nvgt
void reset(const string&in initial = "", bool fixed_length = false);
```

#### Arguments

- `string initial`: The initial data to pass to the decoder, the beginning of the stream you wish to decode. This will be fed to its internal buffer just as if you had initialized it empty and then pushed this block. Defaults to empty, no initial data available.
- `bool fixed_length`: Whether the decoder should operate in fixed-length mode. Defaults to false.

#### Remarks
See constructor for the meanings of the arguments.

Msgpack decoders internally make use of a datastream to handle the translation between bytes and representations the code can work with. All push calls simply append data to this internal buffer, but reading data from it does not cause it to be cycled out. Thus it is advised that you always call reset after you are finished working with a particular burst of streamed msgpack, which re-initializes the internal stream and thus empties this buffer. Failure to do so can result in a memory leak as the stream accumulates more and more data.  
As part of re-initializing the internal stream and states, any values in the process of being decoded are thrown away and irrecoverable, including any recursive decoding for maps and arrays. After a call to reset, the decoder will always be in the state **MPDS_READY**, ready to begin anew.

The maximum recursion depth and strict key mode are not altered by this method, and continue to hold the values passed during object creation.

### push
Feed more data to the decoder.
```nvgt
bool push(const string&in data);
```

#### Arguments

- `string data`: A non-empty string of bytes to be appended to the internal buffer, representing the continuation of the stream since the last push.

#### Returns
`bool`: Whether the decoder believes it can continue decoding now that this data is available.

#### Remarks
If the decoder is in fixed-length mode, push returns false immediately. Otherwise, it will write to its internal buffer and return true if it believes that decoding may be continued.

If the decoder could already have continued to decode data before you pushed this, then the return value is still true but has no relation to the pushed data. Else it decides whether it can do so based on how many bytes it can guess it needs.
If it aborted with **MPDS_MORE_DATA** in the middle of reading things it knows the size of, such as numeric values and the str, bin, and ext types, then true will only be returned if it has enough bytes to read the full value it was expecting. Else if it is in the middle of reading a map or array, where counts are given in terms of items rather than bytes, providing even a single byte may return true, as that may indeed allow it to continue.  
As such, a return value of true does not guarantee that the next read will be able to read the full value, it only suggests it. What it does guarantee, though, is that the decoder has transitioned out of the **MPDS_MORE_DATA** state, and thus further reads may be attempted.
If you are in the **MPDS_MORE_DATA** state and attempt a read, any of those methods will return **MPDS_INVALID_OPERATION** immediately, without changing the decoder's actual state. Once push returns true, reads may be continued as normal.

Multiple calls to push *MUST* pass contiguous, non-overlapping segments of the same encoded msgpack stream or a concatenation of valid, self-contained msgpack streams. Failure to do so may result in a malformed stream and the decoder behaving improperly as a result.

### get_state
Returns the current state of the decoder.
```nvgt
const mp_decoder_state get_state();
```

#### Returns
`mp_decoder_state`: The current state the decoder is in.

#### Remarks
All potential states and their meanings are listed in the *mp_decoder_state* enumeration, except note that **MPDS_INVALID_OPERATION** is only for the sake of return values and is not an actual state the decoder may transition to, so it will never be returned by this method.

### get_value
Retrieves the last completely read value from the decoder and prepares it to read another.
```nvgt
mp_value@ get_value();
```

#### Returns
A handle to a populated value object if available, else null.

#### Remarks
This method should only be called when the decoder's state is **MPDS_READ**, at which point a loaded value handle will be returned. If it is called at any other time, null will be returned. As in other cases, should the value read be nil, a value object loaded with nil will be returned rather than null.

In addition to yielding the current value, this method resets the decoder's state to **MPDS_READY**, prepared for a further read, with one exception. If the decoder is in fixed-length mode and no further bytes are available, the decoder's state is instead reset to **MPDS_END_DATA**, forbidding all further reads.

### discard_value
Throws away the last completely read value from the decoder and prepares it to read another.
```nvgt
bool discard_value();
```

#### Returns
`bool`: True if there was indeed a value to discard, false otherwise.

#### Remarks
This method functions very similarly to `get_value`, including its behavior in regards to the current state. It will return false if the current state is not **MPDS_READ**. It is basically equivalent to calling `get_value` with nowhere to actually store the value, thus throwing the handle away, but is more explicit about it.

### try_read_value
Attempt to read a value from a msgpack stream, working through all steps possible.
```nvgt
mp_decoder_state try_read_value(bool skip = false);
```

#### Arguments

- `bool skip`: Whether to jump over the content of a str, bin or ext value instead of storing it. There is then no value to retrieve, and the state becomes **MPDS_READY**. It has no effect on arrays and maps. Defaults to false.

#### Returns
`mp_decoder_state`: The state of the decoder after the attempted read.

#### Remarks
This convenience method goes as far as it can through each possible state and corresponding read function below, in order to reduce the amount of boilerplate required to read a value from a msgpack stream. Once it has gone as far as it can, the decoder's current state will be returned. If it is **MPDS_READ**, then you are ready to call `get_value` and then potentially call this method again. Other potential states it may return are **MPDS_INVALID** to signify an invalid stream and jammed decoder, **MPDS_MORE_DATA** to signify that more data should be pushed before reading again, or **MPDS_END_DATA** to signify that the stream ran out of bytes immediately upon trying to read format. If any exceptions are thrown by the read methods it calls, they will be passed on to you as the caller, with the decoder's state having been set to **MPDS_INVALID**.

### read_format
Read the format byte, serving as a header for each value, from the msgpack stream, and prepare logic based on it.
```nvgt
mp_decoder_state read_format(mp_format &out outformat = void);
```

#### Arguments

- `mp_format &out outformat`: An output parameter to fill with the format the byte represents. This argument is optional and will default to not communicating anything if not specified.

#### Returns
`mp_decoder_state`: The state of the decoder after attempting to read a format byte. The resulting state indicates what methods should be called next.

#### Remarks
Depending on the specific format encountered, the decoder will most likely need to read more data to build a whole value, but the specifics vary for each format. Sometimes it must read a count (which is also used for reading integers and floats), sometimes it must read an extension type code, sometimes it must read the contents of a string, bin, map or array, and sometimes it can transition to **MPDS_READ** immediately, which is the case for small integers, booleans and nil. It can also return **MPDS_INVALID** indicating an invalid format byte. Attempting to call this method in any state other than **MPDS_READY** will return **MPDS_INVALID_OPERATION** immediately, except that it returns **MPDS_END_DATA** again if the decoder is in that state.

### read_count
Read the count (size) or numeric value of the item indicated by the previously read format.
```nvgt
mp_decoder_state read_count(uint &out outcount = void);
```

#### Arguments

- `uint &out outcount`: An output parameter to fill with the length that was read, if the current format calls for a length in bytes or items. This parameter is optional, and will default to not communicating anything if not specified.

#### Returns
`mp_decoder_state`: The state of the decoder after attempting to read the count. The resulting state indicates what methods should be called next.

#### Remarks
This method reads either a length of a string or size of a container stored in 1, 2, or 4 bytes, or a numeric value stored in 1, 2, 4, or 8 bytes, whether integer or float. The output parameter only has meaning if a length was read (it has no meaning for numeric values) and simply tells the number that was read from the stream. Calling this method in any state other than **MPDS_COUNT** will return **MPDS_INVALID_OPERATION** immediately.

### read_ext_type
Read an extension type code from the stream.
```nvgt
mp_decoder_state read_ext_type(int8 &out out_ext_type = void);
```

#### Arguments

- `int8 &out out_ext_type`: The type code of the extension type for this value. This parameter is optional, and will default to not communicating anything if not specified.

#### Returns
`mp_decoder_state`: The state of the decoder after attempting to read the extension type code. The resulting state indicates what methods should be called next.

#### Remarks
This method simply reads a signed 8-bit integer from the stream, which represents the type code for this extension type. After this is read, the bytes content of the extension will be read. This method is only used for extension types, and calling in any state other than **MPDS_EXT_TYPE** will return **MPDS_INVALID_OPERATION** immediately.

### read_content
Reads the contents of a msgpack value from the stream.
```nvgt
mp_decoder_state read_content(bool skip = false);
```

#### Arguments

- `bool skip`: Whether to jump over the content of a str, bin or ext value instead of storing it. There is then no value to retrieve, and the state becomes **MPDS_READY**. It has no effect on arrays and maps. Defaults to false.

#### Returns
`mp_decoder_state`: The state of the decoder after attempting to read the content. The resulting state indicates what methods should be called next.

#### Remarks
This method is used to read the general content of a msgpack value once its size is known.  
For the str, bin, and ext types, it reads a fixed number of bytes specified by the count and format, and will bail out in the **MPDS_MORE_DATA** state immediately if not enough bytes are available to meet that expected size.  
For the map and array types, which specify their sizes in terms of the number of items they contain, it will go into a recursive reading mode and attempt to read as many values as it can, until it either reads all of the container it was told to or runs out of data. This repeats each time more data is pushed and it is called again.
This may result in the decoder seemingly being stuck in the **MPDS_CONTENT** state for many calls, alternating with **MPDS_MORE_DATA**. This is because any of the other states from the recursive decoder do not make it up to the root decoder to be visible to the caller, as that would break obvious logic of how the root decoder should be operated. Maps and arrays can also be nested arbitrarily.

If the decoder encounters a map with a key of type map, array or ext, **MP_INVALID_KEY_TYPE_EXCEPTION** will be thrown, and it will transition to **MPDS_INVALID**.
If the decoder is in strict key mode, the same will happen for keys of the integer, float, boolean and nil types, as the only valid types in strict key mode are str and bin.  
If the maximum recursion depth is exceeded, the exception **MP_RECURSION_LIMIT_EXCEPTION** will be thrown, and the decoder will transition to **MPDS_INVALID**.  
Should the recursive decoder ever end up in an invalid state, this will reach the root decoder and all of the container will be lost, no partial retrieval is possible.

If the content has been read completely, the decoder will transition to **MPDS_READ** and the value may then be obtained, as there are no steps after this for any kind of value.
Calling this method in any state other than **MPDS_CONTENT** will return **MPDS_INVALID_OPERATION** immediately.

## Example
```NVGT
#include "msgpack.nvgt"

void main() {
	// Data that arrives in two parts, cut in the middle of the second string.
	string data = mp_dumps(mp_value("hello")) + mp_dumps(mp_value("world")) + mp_dumps(mp_value("again"));
	string[] parts = {data.substr(0, 8), data.substr(8)};
	mp_decoder decoder;
	string received;
	for (uint i = 0; i < parts.length(); i++) {
		decoder.push(parts[i]);
		while (decoder.try_read_value() == MPDS_READ)
			received += "Part " + (i + 1) + " completed the value " + decoder.get_value().get_string() + ".\n";
	}
	alert("Decoder", received);
}
```
