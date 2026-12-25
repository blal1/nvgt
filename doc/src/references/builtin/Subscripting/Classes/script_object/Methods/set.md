# set
Change the value of a property.

`bool script_object::set(const string&in name, const ?&in value);`

## Arguments:
* const string&in name: the name of the property.
* const ?&in value: the new value. Put @ in front of it if the property is a handle.

## Returns:
bool: true if the property was changed, or false if there is no such property or the value doesn't match its type.

## Remarks:
Numbers, enums and bools are converted to the type of the property. If the property is an object rather than a handle, the value must have exactly its class and is copied into it.

This writes directly to the property, so no set_ method is called.