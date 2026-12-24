# collect
Removes threads that have been idle for longer than the idle_time given to the constructor.

`void collect();`

## Remarks:
Calling this is optional, as the pool also does it by itself when start(), add_capacity() or join_all() is called.
