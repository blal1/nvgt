# git_repository_commit_iterator
An iterator for walking through the commit history of a repository.

## Remarks:
Created by git_repository::commit_iterate(). Use the postfix ++ operator to advance to the next commit, and access the current commit through the `commit` property.

The iterator supports implicit conversion to git_repository_commit, so you can use it directly where a commit is expected.

## Example:
```nvgt
git_repository_commit_iterator@ iter = repo.commit_iterate();
while (iter++) {
	println(iter.commit.summary);
}
// Using implicit conversion
git_repository_commit_iterator@ iter2 = repo.commit_iterate();
if (iter2++) {
	git_repository_commit@ c = iter2;  // Implicit conversion
	println(c.message);
}
```
