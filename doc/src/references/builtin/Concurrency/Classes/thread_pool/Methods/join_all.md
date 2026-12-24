# join_all
Waits until every function running on the pool has finished.

`void join_all();`

## Remarks:
The calling thread does nothing else while it waits, so calling this on the main thread of a game stops the window from handling events until the work is done. To keep the game responsive, check in your main loop whether the used property has reached 0 instead.

The pool can still be used afterwards.
