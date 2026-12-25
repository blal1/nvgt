# script_get_type
Get the type of a value.

`script_type@ script_get_type(const ?&in value);`

## Arguments:
* const ?&in value: the value. Put @ in front of an object of a class, as it is copied otherwise.

## Returns:
script_type@: the type, or null for null and for numbers and bools other than enums.

## Remarks:
For a handle to a base class or an interface, this is the class that the object was created with.