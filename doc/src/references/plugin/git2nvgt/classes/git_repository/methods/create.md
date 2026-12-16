# create
Initialize a new Git repository.

`int git_repository::create(const string&in path);`

## Arguments:
* const string&in path: the path where the repository should be created.

## Returns:
int: 0 on success, or a negative error code.

## Remarks:
Creates a new non-bare repository with a .git directory and initializes the index.
