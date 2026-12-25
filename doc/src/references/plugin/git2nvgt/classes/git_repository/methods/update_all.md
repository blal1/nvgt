# update_all
Update files that are in the index already to their current contents in the working directory.

1. `int git_repository::update_all(string[]@+ paths);`
2. `int git_repository::update_all(string[]@+ paths, git_repository_match_callback@+ callback, const string&in callback_data = "");`

## Arguments (1):
* string[]@+ paths: patterns for the paths to look at. * stands for any text, including slashes, and the name of a directory for everything in it. {"*"} means all files.

## Arguments (2):
* string[]@+ paths: patterns for the paths to look at. * stands for any text, including slashes, and the name of a directory for everything in it. {"*"} means all files.
* git_repository_match_callback@+ callback: a function that decides for each file, see the documentation of this function definition.
* const string&in callback_data = "": a text that is passed to the callback.

## Returns:
int: 0 on success, or a negative error code.

## Remarks:
New files are not added, use add_all() for that. This is what you want if you only wish to commit changes to files that the repository knows.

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
	file_put_contents(directory + "/known.txt", "a");
	repo.add("known.txt");
	file_put_contents(directory + "/known.txt", "abc");
	file_put_contents(directory + "/new.txt", "This is not added.");
	repo.update_all({"*"});
	println(repo.entry_count); // 1
	println(repo.get_entry(0).file_size); // 3
	repo.close();
}
```
