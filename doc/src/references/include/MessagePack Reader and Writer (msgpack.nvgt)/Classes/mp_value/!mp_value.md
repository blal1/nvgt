# mp_value
Value objects are the basic unit of data in this library, allowing the storage and communication of the complete set of msgpack supported types. All deserialized data, and all data to be serialized, should ultimately be wrapped inside mp_value instances.  

Value objects support automatic conversion to the specified type, but note that attempting to coerce to the wrong type will throw `MP_TYPE_MISMATCH_EXCEPTION`. This conversion may be facilitated by the various `get_*` methods, by calling the type and passing the value, or by leveraging implicit conversion via assignment. This is done to support ease of use, but proper treatment is paramount!

If you wish to support serialization and deserialization of your own custom objects into msgpack, you should implement the `mp_value@ opImplCast()` and `mp_value@ opCast()` methods to yield serialized values from your objects, and a constructor of the form `obj(mp_value@ v)`, which will allow turning a deserialized value handle back into your object, via whatever semantics you deem necessary. In this form each serialized object should be only a single value, likely an array, map or ext type. It is not advised to serialize your objects as completely independent chains of values, as this makes conversion much harder and runs the potential of not knowing when you have enough data when the chain is broken. Implementing `opConv()` and `opImplConv()` is optional, but may allow slightly less verbose code if you wish to construct values from these yourself, before passing them on.

## Constructors

- `mp_value()`: Constructs the nil value, a value that corresponds to the msgpack nil type.
- `mp_value(bool)`: Wraps the bool primitive.
- `mp_value(float)`: Wraps the float primitive.
- `mp_value(double)`: Wraps the double primitive. (1)
- `mp_value(const string&in v, bool is_bin = false)`: Wraps the string primitive. (2)
- `mp_value(mp_value@[]&)`: Wraps an array of value types into the msgpack array type. (3)
- `mp_value(mp_map&)`: Wraps a map object into the msgpack map type. (3)
- `mp_value(mp_ext&)`: Wraps an ext object into the msgpack extension type. (4)
- `mp_value(integer)`: Wraps any of the primitive integer types (u)int8/16/32/64. (5)

### Notes

1. This may be wrapped as either the single-precision or double-precision format depending on the value passed in. If the double can safely be cast to a float with no loss of precision, it will be stored as one.
2. Throws an exception if the string is longer than (2^32)-1 bytes, as that is the highest length that can be represented in msgpack. The function of the **is_bin** boolean is to decide whether it should be packed as msgpack's str or bin types. By default, all strings are packed as text, and should be valid UTF-8. If it should be treated as an opaque bytestring, pass true as the second argument.
3. Throws an exception if the map or array has more than (2^32)-1 items. The passed in value should be a reference rather than a handle to avoid any passing of null. Note that it is possible to modify these objects after a value object wrapping them has been constructed, and this has the potential to change the format if the size has changed. Doing so up until the value has actually been passed to an encoder should be safe, as the value's format property will change to reflect any mutation it picks up. Do not rely on this behavior, however, as mutations may not actually reach the value. Instead, construct values as late as possible to avoid synchronization issues.
4. Throws an exception if the ext object's data is longer than (2^32)-1 bytes.
5. Any numeric values passed in will be coerced to the smallest type capable of representing that number before encoding, to take up the smallest number of bytes. In addition, all positive numbers will be coerced to unsigned types before this takes place, leaving negative numbers to use the signed encodings alone. As such, the format of the resulting value objects depends on the actual number rather than the type that was passed in.

## Methods
### is_nil
Returns true if this value represents nil, false otherwise.
```nvgt
const bool is_nil();
```
#### Remarks
This method exists because nil has no proper value it could get to, and we do not allow null value handles in place of it.

### get_*
Type-specific get methods, the explicit way to get that type from a value.

1. `bool get_bool();`
2. `string get_string();` (1)
3. `float get_float(bool allow_int_source = false);` (2)
4. `double get_double(bool allow_int_source = false);` (2)
5. `uint64 get_uint64();` (3)
6. `int64 get_int64();` (3)
7. `uint32 get_uint32()`, or equivalently `uint get_uint();` (3)
8. `int32 get_int32()`, or equivalently `int get_int();` (3)
9. `uint16 get_uint16();` (3)
10. `int16 get_int16();` (3)
11. `uint8 get_uint8();` (3)
12. `int8 get_int8();` (3)
13. `mp_value@[]@ get_array(bool needs_throw = true);` (4)
14. `mp_map@ get_map(bool needs_throw = true);` (4)
15. `mp_ext@ get_ext(bool needs_throw = true);`

#### Returns
The specified type if possible. If not possible, `MP_TYPE_MISMATCH_EXCEPTION` will be thrown. The last three methods return null instead if `needs_throw` is false.

#### Notes
1. This get method is used for both the str and bin types, as the function of these methods is based on the NVGT types they return. The value's type property will determine whether this should be treated as a text or binary string.
2. The **allow_int_source** parameter determines whether integer types will be coerced to floating point types (true) or whether attempting to do so will throw the type mismatch exception (false). Especially in the case of getting to **float**, loss of precision concerns apply!
3. All of these methods will function so long as the value is of type **MPT_INT**, automatic coercion is internally performed. This means that bits are copied directly and truncated or sign-extended as needed. In particular, this means that you are allowed to get an unsigned type to a signed type and vice versa, which can have undesirable behavior if done wrong! It is safe to get a signed or unsigned type to a larger signed type, and it is always safe to get a smaller type to a larger type if they are both the same signedness. Doing anything else runs the risk of producing unexpected values as a result of two's complement. If you are uncertain exactly what type the value was stored as and thus what conversions are safe, check the value's format property, which tells you exactly what binary representation the value uses, or check the signed property to determine its signedness alone if you intend to use a 64-bit return type.
4. Any mutation performed on the resulting handle may propagate back to the value object it came from, including if this object is stored inside some container. As mentioned above, this may cause the format property in particular to change.

## Properties
### type
The type (format family) of this value expressed as a value from the **mp_type** enumeration.
```nvgt
const mp_type type;
```

### format
The format (specific representation) of this value expressed as a value from the **mp_format** enumeration.
```nvgt
const mp_format format;
```

### signed
Whether the format is a signed numeric value. Useful only for integers.
```nvgt
const int8 signed;
```
This property returns one of three possible values.

- 0: The format is an unsigned type, which is any of the **MPF_UINT** formats or **MPF_POS_FIXINT**.
- 1: The format is a signed type, which is any of the **MPF_INT** formats or **MPF_NEG_FIXINT**.
- -1: The format does not have sign bit semantics. True for every format family besides **MPT_INT** and **MPT_FLOAT**, where **MPT_FLOAT** always returns signed.

## Supported Operations
Value objects support equality comparison (`==`), which compares recursively by type and value. Importantly, this means that due to the type not matching, an integer value will never compare equal to a float value even if they are numerically equal, and likewise a string value will never compare equal to a bin value even if they have the same contents.
Different formats of the same type, however, such as **MPF_FLOAT32** and **MPF_FLOAT64**, will compare equal if the highest upcasts of them both compare equal. This applies to integers as well, which upcast to the 64-bit type of the same sign, except if one format is signed and the other is unsigned. They will always compare unequal in that case, even if they might be equal in their binary representations.

Value objects support implicit and explicit conversion to `bool`, `float`, `double`, `string`, (u)int8/16/32/64, `mp_value@[]`, `mp_map`, and `mp_ext`. They also support implicit and explicit casting to `mp_value@[]@`, `mp_map@`, and `mp_ext@`. In the case of casting to the wrong type, the cast will simply return null, standard for an invalid cast, rather than the type mismatch exception being thrown.

In the case of implicit or explicit conversion to string, all but array, map, and ext are supported. The others will yield a string representation suitable for their format. String and bin will be represented as-is, Floating point types will be stringified from double, integers will be stringified from uint64 or int64 depending on their sign, booleans will be represented by the strings "true" or "false", and nil will be represented by the string "null". Attempting to convert an array, map or ext to string will throw the type mismatch exception.

## Example
```NVGT
#include "msgpack.nvgt"

string describe(mp_value@ v) {
	if (v.is_nil()) return "nil";
	if (v.type == MPT_INT) return "the integer " + v.get_int64();
	if (v.type == MPT_FLOAT) return "the number " + v.get_double();
	if (v.type == MPT_STRING) return "the text " + v.get_string();
	if (v.type == MPT_ARRAY) return "an array with " + v.get_array().length() + " items";
	return "something else";
}

void main() {
	mp_value@[] list = {mp_value(5), mp_value(2.5), mp_value("abc"), mp_value()};
	mp_value@ received = mp_loads(mp_dumps(mp_value(list)));
	string text = "Received " + describe(received) + ":";
	mp_value@[]@ items = received.get_array();
	for (uint i = 0; i < items.length(); i++) text += "\n" + describe(items[i]);
	alert("Values", text);
}
```
