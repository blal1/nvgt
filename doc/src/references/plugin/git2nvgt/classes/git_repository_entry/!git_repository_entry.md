# git_repository_entry
Represents a file in the index of a repository.

## Remarks:
There is no constructor, call get_entry() of the `git_repository` class, which also has an example.

The properties describe the file as it was when it was added, not as it is now in the working directory.

An entry stays usable after you have changed the index or closed the repository, but it still describes the file as it was in the index when you called get_entry().
