# get_method_by_decl
Get a method of the type by its declaration.

`script_function@ script_type::get_method_by_decl(const string&in decl);`

## Arguments:
* const string&in decl: the declaration, such as `int hit(int)`.

## Returns:
script_function@: the method, or null if there is none with this declaration.