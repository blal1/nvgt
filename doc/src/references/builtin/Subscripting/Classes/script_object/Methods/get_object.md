# get_object
Get the object in a property as a script_object.

`script_object@ script_object::get_object(const string&in name);`

## Arguments:
* const string&in name: the name of the property.

## Returns:
script_object@: the object, or null if there is no such property, it is a null handle or a const one, or it doesn't hold an object of a script class.

## Remarks:
Use this rather than get() if the class of the object is unknown.