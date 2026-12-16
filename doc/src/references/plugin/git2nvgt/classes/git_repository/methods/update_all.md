# update_all
Update the index with the current content of tracked files.

```nvgt
int git_repository::update_all(string[]@ paths);
int git_repository::update_all(string[]@ paths, git_repository_match_callback@ callback, const string&in callback_data = "");
```

## Arguments:
* string[]@ paths: an array of pathspec patterns.
* git_repository_match_callback@ callback: optional callback to filter files.
* const string&in callback_data = "": optional data passed to the callback.

## Returns:
int: 0 on success, or a negative error code.

## Remarks:
This updates existing entries in the index to match the working directory. It does not add new files.
