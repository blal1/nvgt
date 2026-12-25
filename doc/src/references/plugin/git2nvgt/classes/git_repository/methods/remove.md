# remove
Remove a file from the index, so that the next commit no longer contains it.

`int git_repository::remove(const string&in path);`

## Arguments:
* const string&in path: the path to the file, relative to the working directory of the repository and with forward slashes.

## Returns:
int: 0 on success, or a negative error code.

## Remarks:
The file in the working directory is not deleted, and remains in earlier commits.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
#pragma console
#pragma plugin git2nvgt

void main() {
	// Create a repository in the directory for temporary files.
	string directory = DIRECTORY_TEMP + "git_example_" + random(1, 1000000000);
	git_repository repo;
	if (repo.create(directory) < 0) {
		println("Could not create the repository: " + git_last_error_text());
		return;
	}
	file_put_contents(directory + "/password.txt", "secret");
	repo.add("password.txt");
	repo.remove("password.txt");
	println(repo.entry_count); // 0
	println(file_exists(directory + "/password.txt")); // true
	repo.close();
}
```
