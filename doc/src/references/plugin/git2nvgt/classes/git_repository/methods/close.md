# close
Close the repository.

`bool git_repository::close();`

## Returns:
bool: true if the repository was closed, false if it wasn't open.

## Remarks:
Frees all resources associated with the repository. Called automatically when the object is destroyed.
