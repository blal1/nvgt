# add_all
Add multiple files to the index using pathspecs.

```nvgt
int git_repository::add_all(string[]@ paths, int flags = 0);
int git_repository::add_all(string[]@ paths, int flags, git_repository_match_callback@ callback, const string&in callback_data = "");
```

## Arguments:
* string[]@ paths: an array of pathspec patterns (e.g., "*.nvgt", "src/*").
* int flags = 0: flags controlling the add behavior.
* git_repository_match_callback@ callback: optional callback to filter which files to add.
* const string&in callback_data = "": optional data passed to the callback.

## Returns:
int: 0 on success, or a negative error code.

## Remarks:
By default, only files that have been modified or are new (untracked) are added. The callback, if provided, is called for each matching file. It should return 0 to add the file, a positive number to skip it, or a negative number to stop the operation, which is then returned by this method.
