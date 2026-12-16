# git_last_error_text
Get a human-readable description of the last libgit2 error.

`string git_last_error_text();`

## Returns:
string: the error message, or an empty string if there was no error.

## Example:
```nvgt
if (repo.open("nonexistent") < 0)
	println("Error: " + git_last_error_text());
```
