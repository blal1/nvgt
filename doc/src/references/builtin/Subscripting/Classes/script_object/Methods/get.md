# get
Get the value of a property.

`bool script_object::get(const string&in name, ?&out value);`

## Arguments:
* const string&in name: the name of the property.
* ?&out value: the variable to store the value in. Put @ in front of it to receive a handle.

## Returns:
bool: true if the value was stored, or false if there is no such property or its type doesn't match the variable.

## Remarks:
Numbers, enums and bools are converted to the type of the variable. For anything else the variable must have the type of the property.

If the property is an object, a handle refers to that object, while a variable without @ receives a copy of it. A handle can also be of a base class or an interface of the object, and is null if the property is a null handle.