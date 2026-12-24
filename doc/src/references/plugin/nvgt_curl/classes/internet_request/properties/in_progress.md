# in_progress
Whether the request is running.

`const bool internet_request::in_progress;`

## Remarks:
This only becomes true once the background thread has started, a moment after the request was made. To wait for a request use `complete` instead, because a loop that waits while `in_progress` is true may end before the request has begun.
