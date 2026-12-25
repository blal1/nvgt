# call
Call a method of the object.

`dictionary@ script_object::call(const string&in method, dictionary@ args = null, array<string>@ errors = null, int max_statement_count = 0);`

`dictionary@ script_object::call(script_function@ method, dictionary@ args = null, array<string>@ errors = null, int max_statement_count = 0);`

## Arguments:
* const string&in method: the name of the method, or its declaration such as `void move(int, int)` if there are several with the same name.
* script_function@ method: the method, as returned by the methods of script_type.
* dictionary@ args = null: the arguments, keyed by their position as strings starting at "1".
* array<string>@ errors = null: if given, receives three elements if the call fails, see script_function::call().
* int max_statement_count = 0: the most statements the method may run before it is stopped, see script_function::call().

## Returns:
dictionary@: a dictionary with the return value under the key "0" and the new values of reference parameters, or null if the call failed or there is no such method.

## Remarks:
The arguments and results work as in script_function::call(). If you call a method often, get it once with script_type::get_method_by_name() and pass it instead of the name, which is faster.