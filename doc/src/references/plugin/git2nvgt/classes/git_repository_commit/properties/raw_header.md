# raw_header
The header of the commit as Git stores it.

`const string git_repository_commit::raw_header;`

## Remarks:
It contains the ids of the tree and the parents, and the author and committer with their times. The message isn't part of it.
