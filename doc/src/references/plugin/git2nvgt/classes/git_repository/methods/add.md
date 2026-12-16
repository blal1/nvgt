# add
Add a file to the index (staging area).

`int git_repository::add(const string&in path);`

## Arguments:
* const string&in path: the relative path to the file within the repository.

## Returns:
int: 0 on success, or a negative error code.

## Remarks:
Stages the specified file for the next commit. The path should be relative to the repository root.

## Example:
```nvgt
repo.add("src/main.nvgt");
repo.add("README.md");
```
