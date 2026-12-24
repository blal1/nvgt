# close
Close the repository.

`bool git_repository::close();`

## Returns:
bool: true if the repository was closed, false if none was open.

## Remarks:
The repository is also closed when the object is destroyed. Changes to the index that you didn't commit are lost.
