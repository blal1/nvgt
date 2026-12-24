# parent_count
The number of parents that the commit has.

`const int git_repository_commit::parent_count;`

## Remarks:
This is 0 for the first commit of a repository, 1 for most others, and 2 or more for merges.
