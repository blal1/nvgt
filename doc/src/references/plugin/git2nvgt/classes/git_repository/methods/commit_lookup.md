# commit_lookup
Get a commit by its id.

`git_repository_commit@ git_repository::commit_lookup(const string&in oid);`

## Arguments:
* const string&in oid: the id of the commit, which consists of 40 hexadecimal digits. The short ids that Git often displays don't work.

## Returns:
git_repository_commit@: the commit, or null if there is none with this id.

## Remarks:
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
	string id = first.id;
	git_repository_commit@ found = repo.commit_lookup(id);
	if (@found != null) println(found.summary); // Add the forest
	if (@repo.commit_lookup(id.substr(0, 7)) == null) println("A short id is not enough.");
	repo.close();
}
```
