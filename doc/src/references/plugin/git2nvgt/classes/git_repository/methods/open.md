# open
Open an existing Git repository.

`int git_repository::open(const string&in path);`

## Arguments:
* const string&in path: the path to the working directory of the repository, or to its .git directory.

## Returns:
int: 0 on success, or a negative error code. If this object has a repository open already, the code is -4.

## Remarks:
The path must be that of the repository itself. Directories above it are not searched.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
#pragma console
#pragma plugin git2nvgt

void main() {
	git_repository repo;
	if (repo.open(".") == 0) println("This directory is a repository with " + repo.entry_count + " files.");
	else println("The repository could not be opened: " + git_last_error_text());
}
```
