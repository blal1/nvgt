# thread_callback
The kind of function that can be run by the thread and thread_pool classes.

`funcdef void thread_callback(dictionary@ args);`

## Arguments:
* dictionary@ args: the dictionary that was passed to thread::start() or thread_pool::start(), or null if there was none.

## Remarks:
As the function can't return a value, store any result in the dictionary, and read it once the function has finished.

An exception that the function doesn't catch is reported and ends the whole program. Use a try block if the program should go on.

Any function of your script with this signature can be passed by name. A method of an object must be wrapped in the funcdef, as in `thread_callback(my_object.my_method)`.
