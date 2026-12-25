# add_all
Put many files into the index.

1. `int git_repository::add_all(string[]@+ paths, int flags = 0);`
2. `int git_repository::add_all(string[]@+ paths, int flags, git_repository_match_callback@+ callback, const string&in callback_data = "");`

## Arguments (1):
* string[]@+ paths: patterns for the paths to look at. * stands for any text, including slashes, and the name of a directory for everything in it. {"*"} means all files.
* int flags = 0: options of libgit2, which can be added together. 1 also adds files that a .gitignore file excludes, but only together with a callback. 2 treats the patterns as plain paths. 4 reports an error if a pattern is the exact path of an ignored file.

## Arguments (2):
* string[]@+ paths: patterns for the paths to look at. * stands for any text, including slashes, and the name of a directory for everything in it. {"*"} means all files.
* int flags: the same as above.
* git_repository_match_callback@+ callback: a function that decides for each file, see the documentation of this function definition.
* const string&in callback_data = "": a text that is passed to the callback.

## Returns:
int: 0 on success, or a negative error code.

## Remarks:
The first version only handles files that are new or have changed in the working directory since they were last added. With a callback, all files that match the patterns are passed to it, whether or not they have changed.

Without a callback, files that were deleted from the working directory stay in the index. Call remove() for each of them.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
#pragma console
#pragma plugin git2nvgt

void main() {
	// Create a repository in the directory for temporary files.
	string directory = DIRECTORY_TEMP + "git_example_" + random(1, 1000000000);
	git_repository repo;
	if (repo.create(directory) < 0) {
		println("Could not create the repository: " + git_last_error_text());
		return;
	}
	file_put_contents(directory + "/main.nvgt", "void main() {}");
	file_put_contents(directory + "/notes.txt", "To do");
	repo.add_all({"*.nvgt"});
	println(repo.entry_count); // 1
	repo.add_all({"*"});
	println(repo.entry_count); // 2
	repo.close();
}
```
