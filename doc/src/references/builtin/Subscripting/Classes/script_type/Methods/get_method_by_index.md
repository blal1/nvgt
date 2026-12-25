# get_method_by_index
Get a method of the type by its index.

`script_function@ script_type::get_method_by_index(uint index);`

## Arguments:
* uint index: the index of the method, from 0 to get_method_count() - 1.

## Returns:
script_function@: the method, or null if the index is out of range.

## Remarks:
Call the method with script_object::call().