# get_property_decl
Get the declaration of a property.

`string script_type::get_property_decl(uint index);`

## Arguments:
* uint index: the index of the property, from 0 to get_property_count() - 1.

## Returns:
string: the declaration, such as `private int health`, or an empty string if the index is out of range.