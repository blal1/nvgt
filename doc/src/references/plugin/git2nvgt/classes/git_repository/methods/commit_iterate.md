# commit_iterate
Go through the history, beginning with the HEAD commit.

`git_repository_commit_iterator@ git_repository::commit_iterate(string[]@+ path_filter = {}, const string&in author_filter = "", const string&in message_filter = "", uint64 min_time_filter = 0, uint64 max_time_filter = 0, uint start = 0, uint count = 0);`

## Arguments:
* string[]@+ path_filter = {}: only find commits that changed files whose paths match one of these patterns.
* const string&in author_filter = "": only find commits where this text occurs in the name or email address of the author or committer.
* const string&in message_filter = "": only find commits where this text occurs in the message.
* uint64 min_time_filter = 0: only find commits from this time on, as a Unix timestamp.
* uint64 max_time_filter = 0: only find commits up to this time, as a Unix timestamp. This only has an effect if it is greater than min_time_filter.
* uint start = 0: skip this many of the commits that match.
* uint count = 0: find at most this many commits, or all if this is 0.

## Returns:
git_repository_commit_iterator@: an iterator, which is positioned before the first commit, or null if no repository is open.

## Remarks:
Upper and lower case letters are different in the filters. The time filters use the time at which the author made the change.

A repository without commits gives an iterator that finds nothing.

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
	git_repository_commit_iterator@ all = repo.commit_iterate();
	while (all++) println(all.commit.summary);
	git_repository_commit_iterator@ by_alice = repo.commit_iterate(author_filter: "Alice");
	while (by_alice++) println("By Alice: " + by_alice.commit.summary);
	git_repository_commit_iterator@ latest = repo.commit_iterate(count: 1);
	if (latest++) println("The latest: " + latest.commit.summary);
	repo.close();
}
```
