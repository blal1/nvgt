# get_type_by_index
Get a class or interface of the module by its index.

`script_type@ script_module::get_type_by_index(uint index);`

## Arguments:
* uint index: the index of the type, from 0 to get_type_count() - 1.

## Returns:
script_type@: the type, or null if the index is out of range.

## Remarks:
If this fails, `get_last_error()` and `get_last_error_text()` tell you why.