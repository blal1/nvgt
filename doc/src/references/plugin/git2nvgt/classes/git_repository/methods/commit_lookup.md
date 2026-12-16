# commit_lookup
Look up a commit by its object ID.

`git_repository_commit@ git_repository::commit_lookup(const string&in oid);`

## Arguments:
* const string&in oid: the full SHA-1 hash of the commit (40 hex characters).

## Returns:
git_repository_commit@: the commit object, or null if not found.
