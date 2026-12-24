# is_empty
Whether the repository is a new one without any commits.

`const int git_repository::is_empty;`

## Remarks:
This is 1 if it is empty, 0 if not, or a negative error code. It is -3 if no repository is open. As it is an int rather than a bool, compare it, for example `if (repo.is_empty == 1)`.
