# commit
Create a commit with the current index contents.

```nvgt
git_repository_commit@ git_repository::commit(const string&in author, const string&in author_email, const string&in message, const string&in ref = "HEAD");
git_repository_commit@ git_repository::commit(const string&in author, const string&in author_email, const string&in committer, const string&in committer_email, const string&in message, const string&in ref = "HEAD");
```

## Arguments:
* const string&in author: the author's name.
* const string&in author_email: the author's email address.
* const string&in committer: the committer's name (second overload only).
* const string&in committer_email: the committer's email address (second overload only).
* const string&in message: the commit message.
* const string&in ref = "HEAD": the reference to update (usually "HEAD").

## Returns:
git_repository_commit@: the newly created commit, or null on failure.

## Remarks:
The first overload uses the author as both author and committer. Stage your changes with add() before calling commit().

## Example:
```nvgt
repo.add("changes.txt");
git_repository_commit@ c = repo.commit("Sam Tupy", "sam@example.com", "Fixed a bug in the audio system");
if (@c != null)
	println("Created commit: " + c.id);
```
