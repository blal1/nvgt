# start
Starts running a function on the thread.

`void start(thread_callback@ routine, dictionary@ args = null);`

## Arguments:
* thread_callback@ routine: the function to run, which must return nothing and take a `dictionary@`.
* dictionary@ args = null: a dictionary passed to the function, or null.

## Remarks:
This returns immediately, without waiting for the function to begin.

The dictionary is shared, not copied. The function can store its results in it, but your code must not touch the dictionary until the function has finished, which join() lets you wait for.

An exception is thrown if the thread is already running. Once its function has returned, the thread can be started again.

If routine is null, nothing happens.

To run a method of an object, wrap it in the funcdef, as in `t.start(thread_callback(my_object.my_method));`.
