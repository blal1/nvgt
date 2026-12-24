# flush
Send every queued message now.

`bool network::flush();`

## Returns:
bool: true if the object is set up, false otherwise.

## Remarks:
This is only useful when the send_immediately property is false. Messages then wait until the next call to request() or flush(), which lets several small ones share a packet. By default every send method flushes on its own.

Unlike request(), this doesn't receive anything.
