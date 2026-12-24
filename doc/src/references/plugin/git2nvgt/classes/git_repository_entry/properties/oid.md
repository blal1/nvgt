# oid
The id of the file's contents, which consists of 40 hexadecimal digits.

`const string git_repository_entry::oid;`

## Remarks:
Files with the same contents have the same id, so you can use this to find out whether a file has changed.
