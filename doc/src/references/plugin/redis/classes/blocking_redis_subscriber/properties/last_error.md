# last_error
The error message from the last failed operation.

`const string blocking_redis_subscriber::last_error;`

## Remarks:
This is empty as long as nothing has gone wrong. As the subscriber works in the background, check it from time to time. It isn't emptied when you subscribe again with the same object, so it may then still hold the reason for the earlier failure.
