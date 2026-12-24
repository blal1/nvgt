# start
Runs a function on a free thread of the pool.

1. `void start(thread_callback@ routine, dictionary@ args = null);`
2. `void start(thread_callback@ routine, dictionary@ args, thread_priority priority);`
3. `void start(thread_callback@ routine, dictionary@ args, const string&in name);`
4. `void start(thread_callback@ routine, dictionary@ args, const string&in name, thread_priority priority);`

## Arguments:
* thread_callback@ routine: the function to run, which must return nothing and take a `dictionary@`.
* dictionary@ args = null: a dictionary passed to the function, or null. Your code must not touch it until the function has finished.
* const string&in name (3, 4): the name the thread has while it runs this function.
* thread_priority priority (2, 4): the priority the thread has while it runs this function.

## Remarks:
This returns immediately, without waiting for the function to begin. A new thread is created if all the existing ones are busy and max_capacity hasn't been reached.

If no thread is available, an exception with the text "No thread available" is thrown and the function isn't run.
