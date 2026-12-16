# open
Open an existing Git repository.

`int git_repository::open(const string&in path);`

## Arguments:
* const string&in path: the path to the repository's working directory or .git folder.

## Returns:
int: 0 on success, or a negative error code. Use git_last_error_text() for details.

## Remarks:
If a repository is already open, this method returns an error. Call close() first if needed.
