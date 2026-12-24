# git_repository_commit
Represents a commit in a Git repository.

## Remarks:
There is no constructor. You get commits from commit(), commit_lookup() and commit_iterate() of the `git_repository` class, and from get_parent() of another commit.

All properties are read-only, as a commit can't be changed.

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
	file_put_contents(directory + "/map.txt", "forest");
	repo.add("map.txt");
	git_repository_commit@ commit = repo.commit("Alice", "alice@example.com", "Add the forest\n\nThere are no sounds for it yet.");
	println("Id: " + commit.id);
	println("Author: " + commit.author + ", " + commit.author_email);
	timestamp time(int64(commit.time) * 1000000);
	println("Time: " + time.format("%Y-%m-%d %H:%M") + " UTC");
	println("Summary: " + commit.summary);
	println("Body: " + commit.body);
	repo.close();
}
```
