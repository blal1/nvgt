# commit
The commit that the iterator is at.

`const git_repository_commit@ git_repository_commit_iterator::commit;`

## Remarks:
This is null until you have advanced the iterator with `iterator++` for the first time.
