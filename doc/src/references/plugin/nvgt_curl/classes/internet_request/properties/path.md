# path
The file path where the response body is saved.

`const string internet_request::path;`

## Remarks:
When this property is set (via constructor or `set_path()`), the response body is written directly to the specified file instead of being stored in `response_body`. This is essential for downloading large files to avoid memory issues.

This is a read-only property; use `set_path()` to change it.
