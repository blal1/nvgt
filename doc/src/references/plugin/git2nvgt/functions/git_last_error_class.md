# git_last_error_class
Find out which part of libgit2 the last error came from.

`int git_last_error_class();`

## Returns:
int: a value of the git_error_t enum of libgit2, or 0 if there was no error.

## Remarks:
Some values are 2 for errors from the operating system, 3 for invalid arguments, 6 for repositories, 10 for the index and 11 for objects. The plugin has no constants for them. This is a different number from the error code that a method returned.
