# create
Create a new Git repository and open it.

`int git_repository::create(const string&in path);`

## Arguments:
* const string&in path: the path to the working directory of the new repository. It is created if it doesn't exist.

## Returns:
int: 0 on success, or a negative error code. If this object has a repository open already, the code is -4.

## Remarks:
If the directory has files in it already, they are kept, but you still need to add them. If it is a repository already, that one is opened and nothing is lost.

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
	println("The files belong into " + repo.workdir);
	println("Git keeps its data in " + repo.path);
	repo.close();
}
```
