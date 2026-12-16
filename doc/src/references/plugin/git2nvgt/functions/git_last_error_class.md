# git_last_error_class
Get the error class of the last libgit2 error.

`int git_last_error_class();`

## Returns:
int: an error class constant indicating the type of error (e.g., GIT_ERROR_NONE, GIT_ERROR_NOMEMORY, GIT_ERROR_OS, etc.).
