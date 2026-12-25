# get_interface
Get an interface that the class implements.

`script_type@ script_type::get_interface(uint index);`

## Arguments:
* uint index: the index of the interface, from 0 to get_interface_count() - 1.

## Returns:
script_type@: the interface, or null if the index is out of range.