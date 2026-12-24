# get_function_signature
Get the declaration of a function from a handle to it or from a funcdef.

`string get_function_signature(?&in function);`

## Arguments:
* ?&in function: a handle to a function, such as `@my_function`, or a variable of a funcdef type that holds one.

## Returns:
string: the declaration of the function, such as `void on_hit(int)`.

## Remarks:
An exception is thrown if what is passed isn't a function handle, or if the handle is null.
