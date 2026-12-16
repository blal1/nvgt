# remove
Remove a file from the index.

`int git_repository::remove(const string&in path);`

## Arguments:
* const string&in path: the relative path to the file.

## Returns:
int: 0 on success, or a negative error code.

## Remarks:
This removes the file from the staging area but does not delete the file from the working directory.
