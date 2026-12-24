# thread_pool properties
These are the properties of the thread_pool class.

* `const int capacity`: the most threads the pool may have.
* `const int allocated`: how many threads exist at the moment, busy or not.
* `const int used`: how many threads are running a function.
* `const int available`: how many more functions could be started right now.
* `const string name`: the name of the pool, which is empty for the pools you create and "default" for thread_pool_default.
* `int stack_size`: the size in bytes of the stack given to new threads, where 0 means the default of the operating system. Changing it doesn't affect the threads that already exist.
