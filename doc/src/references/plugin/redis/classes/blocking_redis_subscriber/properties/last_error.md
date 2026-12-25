# last_error
The error message from the last failed operation.

`const string blocking_redis_subscriber::last_error;`

## Remarks:
This is empty as long as nothing has gone wrong. As the subscriber works in the background, check it from time to time. It is emptied when you subscribe again with the same object.

The global function `get_last_error()` returns a code for the error that has ended the subscriber once you have read the is_running property or asked for messages.
