# git_repository
Represents a Git repository and provides methods for interacting with it.

`git_repository@ git_repository();`

## Remarks:
The git_repository class allows you to open existing repositories or create new ones, manage the index (staging area), create commits, and inspect the repository's history.

After creating a git_repository object, call open() to open an existing repository or create() to initialize a new one.

## Example:
```nvgt
git_repository@ repo = git_repository();
if (repo.open(".") == 0) {
	println("Opened repository at: " + repo.path);
	// Work with the repository...
	repo.close();
}
```
