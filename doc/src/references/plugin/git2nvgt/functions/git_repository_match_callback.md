# git_repository_match_callback
The kind of function that decides which files add_all(), update_all() and remove_all() of the `git_repository` class handle.

`int git_repository_match_callback(git_repository@ repo, const string&in path, const string&in user_data);`

## Arguments:
* git_repository@ repo: the repository.
* const string&in path: the path to the file, relative to the working directory of the repository.
* const string&in user_data: the text that you gave to the method.

## Returns:
int: 0 to handle the file, a positive number to skip it, or a negative number to stop. In the last case, the method returns this number.

## Remarks:
Don't change the index within the callback.

If the callback throws an exception, the method stops and returns -7.

## Example:
```NVGT
#pragma console
#pragma plugin git2nvgt

int skip_file(git_repository@ repo, const string&in path, const string&in user_data) {
	return path == user_data ? 1 : 0;
}

void main() {
	// Create a repository in the directory for temporary files.
	string directory = DIRECTORY_TEMP + "git_example_" + random(1, 1000000000);
	git_repository repo;
	if (repo.create(directory) < 0) {
		println("Could not create the repository: " + git_last_error_text());
		return;
	}
	file_put_contents(directory + "/map.txt", "Some text");
	file_put_contents(directory + "/notes.txt", "Some text");
	if (repo.add_all({"*"}, 0, skip_file, "notes.txt") < 0) println("Error: " + git_last_error_text());
	println(repo.entry_count); // 1
	repo.close();
}
```
