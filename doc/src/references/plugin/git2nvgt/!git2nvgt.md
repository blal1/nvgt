# git2nvgt
The git2nvgt plugin provides a wrapper for libgit2, allowing NVGT scripts to interact with Git repositories. You can open repositories, stage files, create commits, iterate through commit history, generate diffs, and more.

This plugin is useful for games or tools that need to manage version-controlled content, track changes, or provide revision history features.

To activate it, add the following line to your script:

`#pragma plugin git2nvgt`

A compiled game that uses the plugin will ship with the plugin's library (git2nvgt.dll on Windows, etc.) and the libgit2 library.

The plugin adds these to the script engine:
* The `git_repository` class for working with Git repositories
* The `git_repository_commit` class representing a commit
* The `git_repository_entry` class representing an index entry
* The `git_repository_commit_iterator` class for iterating through commits
* The `git_repository_match_callback` function delegate for path matching
* Global functions `git_last_error_class()` and `git_last_error_text()`

## Example:
```nvgt
#pragma plugin git2nvgt
void main() {
	git_repository@ repo = git_repository();
	// Open an existing repository
	int result = repo.open("C:/my_project");
	if (result < 0) {
		println("Failed to open repository: " + git_last_error_text());
		return;
	}
	println("Repository path: " + repo.path);
	println("Working directory: " + repo.workdir);
	println("Is empty: " + repo.is_empty);
	// List files in the index
	println("Files in index: " + repo.entry_count);
	for (uint i = 0; i < repo.entry_count; i++) {
		git_repository_entry@ entry = repo.get_entry(i);
		if (@entry != null)
			println("  " + entry.path);
	}
	// Iterate through recent commits
	println("\nRecent commits:");
	git_repository_commit_iterator@ iter = repo.commit_iterate();
	int count = 0;
	while (iter++ and count < 5) {
		git_repository_commit@ c = iter.commit;
		println("  " + c.id.substr(0, 8) + " - " + c.summary);
		println("    Author: " + c.author + " <" + c.author_email + ">");
		count++;
	}
	repo.close();
}
```
