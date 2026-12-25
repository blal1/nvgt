# commit
Create a commit from the files in the index.

1. `git_repository_commit@ git_repository::commit(const string&in author, const string&in author_email, const string&in message, const string&in ref = "HEAD");`
2. `git_repository_commit@ git_repository::commit(const string&in author, const string&in author_email, const string&in committer, const string&in committer_email, const string&in message, const string&in ref = "HEAD");`

## Arguments (1):
* const string&in author: the name of the author.
* const string&in author_email: the email address of the author.
* const string&in message: the commit message.
* const string&in ref = "HEAD": the reference that will point to the new commit. "HEAD" means the current branch.

## Arguments (2):
* const string&in author: the name of the author.
* const string&in author_email: the email address of the author.
* const string&in committer: the name of the person who creates the commit.
* const string&in committer_email: the email address of the person who creates the commit.
* const string&in message: the commit message.
* const string&in ref = "HEAD": the reference that will point to the new commit. "HEAD" means the current branch.

## Returns:
git_repository_commit@: the new commit, or null on failure. For example, names and email addresses can't be empty.

## Remarks:
In the first version, the author is also the committer.

The parent of the new commit is the one that the reference pointed to before. If there was none, this becomes the first commit.

The first line of the message is its summary. Leave an empty line after it if you want to write more. Spaces and empty lines at the end are removed.

This doesn't check whether anything has changed, so calling it without adding files creates a commit with the same contents as the previous one.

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
	file_put_contents(directory + "/map.txt", "forest");
	repo.add("map.txt");
	git_repository_commit@ commit = repo.commit("Alice", "alice@example.com", "Add the forest\n\nThere are no sounds for it yet.");
	if (@commit == null) println("Could not commit: " + git_last_error_text());
	else println(commit.summary); // Add the forest
	repo.close();
}
```
