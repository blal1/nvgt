# is_running
Whether the subscriber thread is currently running.

`const bool blocking_redis_subscriber::is_running;`

## Remarks:
This is true from a successful call to subscribe() until stop() is called. It stays true if the connection fails or is lost, so check last_error to notice that.
