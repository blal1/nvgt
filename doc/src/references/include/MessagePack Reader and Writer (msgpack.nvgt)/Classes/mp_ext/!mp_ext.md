# mp_ext
An mp_ext object is used to represent msgpack extension types, which are a tuple of an 8-bit signed integer (the type code) and a byte string (the data payload).

## Constructor
Construct an ext object with the given type code and data. Note that the msgpack spec itself reserves type codes -128..-1, so only 0..127 should be used for application-specific types.
```nvgt
mp_ext(int8 type, const string&in data);
```
The second form stores a vector, see below.
```nvgt
mp_ext(vector& v);
```

## Properties
### type
The type code, as an 8-bit signed integer.
```nvgt
const int8 type;
```

### data
The payload of the extension type.
```nvgt
const string data;
```

## Supported Operations
Ext objects support equality comparison (`==`) which compares by type and data.

An ext object with the type code **MP_EXT_TIMESTAMP** can be cast to an **mp_timestamp** object.

An ext object with the type code **MP_EXT_VECTOR** can be converted to a **vector** object defined by NVGT, using the explicit conversion of the form `vector(ext)`. The type mismatch exception is thrown if the type code is another one or the payload isn't 12 bytes long.
A **vector** object can likewise be implicitly or explicitly converted to an ext object.  
The serialization of vectors, which is a custom implementation by this library, is achieved by using the type code 86 (ASCII V), and a payload consisting of the three floats (in network byte order) written in the order x y z.
