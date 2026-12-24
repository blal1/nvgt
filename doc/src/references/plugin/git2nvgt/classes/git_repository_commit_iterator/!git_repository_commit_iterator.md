# git_repository_commit_iterator
Goes through the history of a repository.

## Remarks:
There is no constructor, call commit_iterate() of the `git_repository` class.

The iterator begins before the first commit. Each `iterator++` moves it to the next one, and returns true if there was another commit or false at the end. So a loop like `while (iterator++)` visits all of them. Advance it at least once before you read the `commit` property.

The iterator also converts to a `git_repository_commit@` when it is assigned to one, with the same result as reading the property.

To begin again, call commit_iterate() again.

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
	git_repository_commit_iterator@ iterator = repo.commit_iterate();
	while (iterator++) println(iterator.commit.summary); // Add the cave, then Add the forest
	repo.close();
}
```
