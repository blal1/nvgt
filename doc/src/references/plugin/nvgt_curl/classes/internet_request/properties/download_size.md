# download_size
The size of the response in bytes, or 0 if it isn't known.

`const double internet_request::download_size;`

## Remarks:
This is 0 until the server has sent the size, and stays 0 if it never does.
