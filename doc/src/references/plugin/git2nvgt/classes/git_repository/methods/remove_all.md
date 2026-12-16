# remove_all
Remove multiple files from the index using pathspecs.

```nvgt
int git_repository::remove_all(string[]@ paths);
int git_repository::remove_all(string[]@ paths, git_repository_match_callback@ callback, const string&in callback_data = "");
```

## Arguments:
* string[]@ paths: an array of pathspec patterns.
* git_repository_match_callback@ callback: optional callback to filter files.
* const string&in callback_data = "": optional data passed to the callback.

## Returns:
int: 0 on success, or a negative error code.
