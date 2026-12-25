# get_entry
Get a file in the index.

`git_repository_entry@ git_repository::get_entry(uint index);`

## Arguments:
* uint index: the position of the file, from 0 to entry_count - 1. Files are sorted by path.

## Returns:
git_repository_entry@: the file, or null if the position is too high.

## Remarks:
The entry is a copy, so it stays usable after the index was changed or the repository was closed, but it doesn't change along with the index. Get it again to see the changes.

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
	file_put_contents(directory + "/b.txt", "Some text");
	file_put_contents(directory + "/a.txt", "Text");
	repo.add_all({"*"});
	for (int i = 0; i < repo.entry_count; i++) {
		git_repository_entry@ entry = repo.get_entry(i);
		println(entry.path + ": " + entry.file_size + " bytes");
	}
	repo.close();
}
```
