# mp_format
The exact format that a value is or will be encoded in, as returned by the `format` property of `mp_value`. Most programs only need the type instead, see `mp_type`.

* MPF_POS_FIXINT, MPF_UINT8, MPF_UINT16, MPF_UINT32, MPF_UINT64: integers that are zero or more.
* MPF_NEG_FIXINT, MPF_INT8, MPF_INT16, MPF_INT32, MPF_INT64: signed integers.
* MPF_FLOAT32, MPF_FLOAT64: floating point numbers.
* MPF_NIL, MPF_FALSE, MPF_TRUE: nil and the two booleans.
* MPF_FIXSTR, MPF_STR8, MPF_STR16, MPF_STR32: text.
* MPF_BIN8, MPF_BIN16, MPF_BIN32: binary data.
* MPF_FIXARRAY, MPF_ARRAY16, MPF_ARRAY32: arrays.
* MPF_FIXMAP, MPF_MAP16, MPF_MAP32: maps.
* MPF_FIXEXT1, MPF_FIXEXT2, MPF_FIXEXT4, MPF_FIXEXT8, MPF_FIXEXT16, MPF_EXT8, MPF_EXT16, MPF_EXT32: extension types.
* MP_INVALID: the one byte that never starts a value.
* MPF_UNDETERMINED: a placeholder that no value has.
