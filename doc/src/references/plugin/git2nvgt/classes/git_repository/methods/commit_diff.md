# commit_diff
Generate a diff between two commits.

`string git_repository::commit_diff(git_repository_commit@+ commit1, git_repository_commit@+ commit2, uint context_lines = 3, uint interhunk_lines = 0, uint flags = 0, uint format = 1, string[]@+ pathspec = {}, const string&in old_prefix = "a", const string&in new_prefix = "b");`

## Arguments:
* git_repository_commit@+ commit1: the first (older) commit, or null for empty tree.
* git_repository_commit@+ commit2: the second (newer) commit.
* uint context_lines = 3: number of context lines around changes.
* uint interhunk_lines = 0: maximum lines between hunks to merge them.
* uint flags = 0: diff flags.
* uint format = 1: output format (1 = patch, 2 = raw).
* string[]@+ pathspec = {}: limit diff to these paths.
* const string&in old_prefix = "a": prefix for old file paths.
* const string&in new_prefix = "b": prefix for new file paths.

## Returns:
string: the diff output as a string in the specified format.

## Example:
```nvgt
git_repository_commit@ head = repo.commit_lookup("abc123...");
git_repository_commit@ parent = head.get_parent(0);
string diff = repo.commit_diff(parent, head);
println(diff);
```
