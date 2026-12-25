# remove_all
Remove many files from the index.

1. `int git_repository::remove_all(string[]@+ paths);`
2. `int git_repository::remove_all(string[]@+ paths, git_repository_match_callback@+ callback, const string&in callback_data = "");`

## Arguments (1):
* string[]@+ paths: patterns for the paths to look at. * stands for any text, including slashes, and the name of a directory for everything in it. {"*"} means all files.

## Arguments (2):
* string[]@+ paths: patterns for the paths to look at. * stands for any text, including slashes, and the name of a directory for everything in it. {"*"} means all files.
* git_repository_match_callback@+ callback: a function that decides for each file, see the documentation of this function definition.
* const string&in callback_data = "": a text that is passed to the callback.

## Returns:
int: 0 on success, or a negative error code.

## Remarks:
The files in the working directory are not deleted.

The first version only handles files that are new or have changed in the working directory since they were last added. With a callback, all files that match the patterns are passed to it, whether or not they have changed. To remove a single file whether or not it has changed, use remove().

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
