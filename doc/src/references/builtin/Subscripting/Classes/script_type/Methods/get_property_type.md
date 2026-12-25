# get_property_type
Get the type of a property.

`script_type@ script_type::get_property_type(uint index);`

## Arguments:
* uint index: the index of the property, from 0 to get_property_count() - 1.

## Returns:
script_type@: the type, or null if the property is a number or bool, or if the index is out of range.

## Remarks:
A handle to an object has the same type here as an object. The declaration of the property tells which one it is.