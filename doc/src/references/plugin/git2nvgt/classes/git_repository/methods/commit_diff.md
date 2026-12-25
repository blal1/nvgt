# commit_diff
Show the differences between 2 commits as text.

`string git_repository::commit_diff(git_repository_commit@+ commit1, git_repository_commit@+ commit2, uint context_lines = 3, uint interhunk_lines = 0, uint flags = 0, uint format = 1, string[]@+ pathspec = {}, const string&in old_prefix = "a", const string&in new_prefix = "b");`

## Arguments:
* git_repository_commit@+ commit1: the older commit.
* git_repository_commit@+ commit2: the newer commit.
* uint context_lines = 3: how many unchanged lines to show before and after each change.
* uint interhunk_lines = 0: changes with at most this many unchanged lines between them are shown together.
* uint flags = 0: options from git_diff_option_t of libgit2.
* uint format = 1: what the text contains, see remarks.
* string[]@+ pathspec = {}: patterns for the paths of the files to compare, or an empty array for all files.
* const string&in old_prefix = "a": what is written before the paths of old files.
* const string&in new_prefix = "b": what is written before the paths of new files.

## Returns:
string: the differences, or an empty string if there are none, if a commit is null, or on failure.

## Remarks:
The formats are:
* 1: a complete patch, as the git diff command shows it. Lines that were added begin with a plus sign, and removed ones with a minus sign.
* 2: only the header of the patch for each file.
* 3: one line per file, with the modes and ids of both versions.
* 4: only the names of the files.
* 5: a letter for each file that tells what happened to it, such as A for added, M for modified and D for deleted, followed by a tab and the name.

The first commit of a repository has no parent to compare it to, so this method can't show what it contains.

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
	println(repo.commit_diff(first, second)); // A patch with the line "+cave"
	println(repo.commit_diff(first, second, format: 4)); // map.txt
	repo.close();
}
```
