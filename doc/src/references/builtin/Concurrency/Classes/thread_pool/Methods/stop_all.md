# stop_all
Waits for the functions in progress to finish, then removes all the threads of the pool.

`void stop_all();`

## Remarks:
The functions aren't interrupted. If one of them takes more than 10 seconds to end, this gives up waiting for it and returns.

Make this the last thing you do with a pool. To only wait for the work to be done, use join_all().
