# close
Close the repository.

`bool git_repository::close();`

## Returns:
bool: true if the repository was closed, false if none was open.

## Remarks:
The repository is also closed when the object is destroyed. Changes to the index that you didn't commit are lost.

Commits, iterators and entries that you already got from the repository stay usable. As long as you hold a commit or an iterator, some of the repository's files can remain open, so let go of them before you delete its directory.
