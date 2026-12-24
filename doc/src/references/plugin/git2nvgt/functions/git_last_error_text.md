# git_last_error_text
Get a description of the last error.

`string git_last_error_text();`

## Returns:
string: the description, or an empty string if there was no error.

## Remarks:
Only call this after a method has failed. After a success, the text can still be that of an earlier error.

The text can contain messages from the operating system in the language of the user, so don't compare it to anything.

## Example:
```NVGT
#pragma console
#pragma plugin git2nvgt

void main() {
	git_repository repo;
	if (repo.open("nonexistent") < 0) println("Error: " + git_last_error_text());
}
```
