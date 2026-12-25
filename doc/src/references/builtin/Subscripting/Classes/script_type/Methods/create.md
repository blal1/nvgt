# create
Create an object of the class.

`script_object@ script_type::create(dictionary@ args = null, array<string>@ errors = null);`

## Arguments:
* dictionary@ args = null: the arguments of the constructor, keyed by their position as strings starting at "1", or null to use the constructor without parameters.
* array<string>@ errors = null: if given, receives a description of what went wrong if no object could be created.

## Returns:
script_object@: the new object, or null if the type isn't a class, is abstract, has no constructor for these arguments, or if the constructor threw an exception.

## Remarks:
The first constructor that has the right number of parameters and accepts the types of the arguments is called. Any number is accepted for a parameter that is a number.

Use `cast<some_class>(object)` to get a normal handle to the object if the code that creates it knows its class, or an interface or shared class that it is based on.