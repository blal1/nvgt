# get_property_count
Get the number of properties of the type, including inherited ones.

`uint script_type::get_property_count();`

## Returns:
uint: the number of properties.

## Remarks:
Only variables of the class count, not the get_ and set_ methods of virtual properties.