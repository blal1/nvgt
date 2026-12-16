# commit_iterate
Create an iterator for walking through the commit history.

`git_repository_commit_iterator@ git_repository::commit_iterate(string[]@ path_filter = {}, const string&in author_filter = "", const string&in message_filter = "", uint64 min_time_filter = 0, uint64 max_time_filter = 0, uint start = 0, uint count = 0);`

## Arguments:
* string[]@ path_filter = {}: only include commits that modified files matching these paths.
* const string&in author_filter = "": only include commits where author or committer name/email contains this string.
* const string&in message_filter = "": only include commits where the message contains this string.
* uint64 min_time_filter = 0: minimum commit timestamp (Unix time).
* uint64 max_time_filter = 0: maximum commit timestamp (Unix time).
* uint start = 0: skip this many matching commits before returning results.
* uint count = 0: return at most this many commits (0 = unlimited).

## Returns:
git_repository_commit_iterator@: an iterator starting at HEAD.

## Example:
```nvgt
// Get all commits
git_repository_commit_iterator@ iter = repo.commit_iterate();
// Get commits by a specific author
git_repository_commit_iterator@ iter2 = repo.commit_iterate({}, "Sam");
// Get commits that modified a specific file
string[] paths = {"src/main.nvgt"};
git_repository_commit_iterator@ iter3 = repo.commit_iterate(paths);
```
