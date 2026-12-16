# get_parent
Get a parent commit by index.

`git_repository_commit@ git_repository_commit::get_parent(uint index);`

## Arguments:
* uint index: the parent index (0-based).

## Returns:
git_repository_commit@: the parent commit, or null if the index is out of range.

## Example:
```nvgt
// Get the first parent (usually the previous commit on the same branch)
git_repository_commit@ parent = commit.get_parent(0);
// For merge commits, get the second parent (the merged branch)
if (commit.parent_count > 1) {
	git_repository_commit@ merged = commit.get_parent(1);
}
```
