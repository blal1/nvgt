# get_parent
Get the commit that this one is based on.

`git_repository_commit@ git_repository_commit::get_parent(uint index);`

## Arguments:
* uint index: which parent to get, from 0 to parent_count - 1.

## Returns:
git_repository_commit@: the parent, or null if there is none with this index.

## Remarks:
Parent 0 is the previous commit on the same branch. A commit that merged another branch has the last commit of that branch as parent 1.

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
	file_put_contents(directory + "/map.txt", "forest\n");
	repo.add("map.txt");
	git_repository_commit@ first = repo.commit("Alice", "alice@example.com", "Add the forest");
	file_put_contents(directory + "/map.txt", "forest\ncave\n");
	repo.add("map.txt");
	git_repository_commit@ second = repo.commit("Bob", "bob@example.com", "Add the cave");
	println(second.get_parent(0).summary); // Add the forest
	if (@first.get_parent(0) == null) println("The first commit has no parent.");
	repo.close();
}
```
