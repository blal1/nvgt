# add
Put a file into the index as it is now, so that it is part of the next commit.

`int git_repository::add(const string&in path);`

## Arguments:
* const string&in path: the path to the file, relative to the working directory of the repository and with forward slashes.

## Returns:
int: 0 on success, or a negative error code, for example -3 if the file doesn't exist.

## Remarks:
This works both for new files and for ones that have changed. If you change a file after adding it, add it again. To add many files, use add_all().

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
	directory_create(directory + "/data");
	file_put_contents(directory + "/data/items.txt", "sword");
	if (repo.add("data/items.txt") == 0) println("Added");
	if (repo.add("missing.txt") < 0) println("Not added: " + git_last_error_text());
	repo.close();
}
```
