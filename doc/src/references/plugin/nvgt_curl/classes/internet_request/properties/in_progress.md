# in_progress
Whether the request is running.

`const bool internet_request::in_progress;`

## Remarks:
This is true from the moment a request is started until it is finished. While it is true, the response properties are still being written, so don't read them, and changes to the settings through methods such as set_url() are ignored.
