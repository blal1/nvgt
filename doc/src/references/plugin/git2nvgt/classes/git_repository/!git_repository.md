# git_repository
Represents a Git repository.

`git_repository();`

## Remarks:
A new object has no repository yet. Call open() to open an existing one, or create() to make a new one. An object can only have one repository open at a time.

To save a state of your files, call add() or add_all() to put them into the index, and then commit(). Changes to the index are only written to the disk by commit(). If you close the repository without it, they are lost.

Methods that return an int give 0 on success and a negative error code from libgit2 on failure. Call git_last_error_text() for a description.

Methods that return an object give null if no repository is open or if something else goes wrong.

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
	file_put_contents(directory + "/readme.txt", "Hello");
	repo.add("readme.txt");
	println("Files in the index: " + repo.entry_count);
	git_repository_commit@ commit = repo.commit("Alice", "alice@example.com", "Add the readme file");
	if (@commit != null) println("Created the commit " + commit.id);
	repo.close();
}
```
