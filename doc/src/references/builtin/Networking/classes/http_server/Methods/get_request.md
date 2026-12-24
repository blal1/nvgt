# get_request
Fetch the next request.

`http_server_request@ http_server::get_request(const timespan&in timeout = 0);`

## Arguments:
* const timespan&in timeout = 0: the longest time to wait for a request, in microseconds, such as `100 * MILLISECONDS`.

## Returns:
http_server_request@: the request, or null if there is none.

## Remarks:
Without a timeout this returns at once, so it can be called in the game loop. A request arrives here once all of its body has been received.
