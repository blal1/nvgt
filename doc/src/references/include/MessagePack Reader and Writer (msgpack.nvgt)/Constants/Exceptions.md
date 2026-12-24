# Exceptions
These string constants are used in throw statements for common cases, making the job of exception checking slightly easier on the caller. Note, however, that not all exception scenarios are covered by these constants, some exceptions are only thrown in one possible case and thus are not defined here.
All exceptions thrown by this library start with the string "msgpack " to help a little with checking such things, for example with the `starts_with` method of the string.

- `MP_TYPE_MISMATCH_EXCEPTION`: Thrown when an attempted type conversion is impossible.
- `MP_INVALID_KEY_TYPE_EXCEPTION`: Thrown when an unsupported key type is encountered when encoding or decoding a map. Whether a given type is supported depends on the setting of strict key mode.
- `MP_RECURSION_LIMIT_EXCEPTION`: Thrown when the maximum recursion depth is exceeded when encoding or decoding.
- `MP_LARGE_VALUE_EXCEPTION`: Thrown when attempting to encode a value that exceeds the representable bounds in msgpack. This happens when the length of a string or ext data, the number of values in an array, or the number of pairs in a map exceeds (2^32)-1.
