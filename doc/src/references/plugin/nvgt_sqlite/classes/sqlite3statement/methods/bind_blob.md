# bind_blob
Bind binary data (BLOB) to a parameter.

`int sqlite3statement::bind_blob(int index, const string&in data, bool transient = true);`

## Arguments:
* int index: the parameter index (1-based).
* const string&in data: the binary data as a string.
* bool transient = true: if true, SQLite makes a private copy of the data.

## Returns:
int: SQLITE_OK on success.

## Remarks:
In NVGT, strings can hold arbitrary binary data. This method preserves null bytes and other non-printable characters.
