# is_running
Whether the subscriber thread is currently running.

`const bool blocking_redis_subscriber::is_running;`

## Remarks:
This is true from a successful call to subscribe() until stop() is called or the thread ends by itself, for example because no connection could be made or the server closed it. last_error then holds the reason.
