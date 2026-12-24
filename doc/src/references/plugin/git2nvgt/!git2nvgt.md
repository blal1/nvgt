# git2nvgt
The git2nvgt plugin lets scripts work with Git repositories, by means of the libgit2 library. You can create and open repositories, stage files, create commits, go through the history and show what a commit changed. Git doesn't need to be installed.

This is useful for tools that you write around your game, for example one that makes a changelog out of the commits. It is also a way for a game to keep the history of data that players edit, such as maps.

To activate it, add the following line to your script:

`#pragma plugin git2nvgt`

A compiled game that uses the plugin must be distributed with the library of the plugin (git2nvgt.dll on Windows) and libgit2.

The plugin works on repositories on the disk only. It has no methods to clone, push or pull, nor to create or switch branches.

The plugin adds these to the script engine:
* The `git_repository` class, a repository. Begin with this one.
* The `git_repository_commit` class, a commit.
* The `git_repository_commit_iterator` class, which goes through the history.
* The `git_repository_entry` class, a file in the index.
* The `git_repository_match_callback` function definition, for deciding which files to stage.
* The global functions git_last_error_class() and git_last_error_text().

## Requirements
All methods wait until the work is done, which can take a while in large repositories. There is nothing to call in a loop. Don't use the same `git_repository` in several threads at once.

libgit2 is under version 2 of the GNU General Public License with a linking exception. This exception allows programs of any license to be linked with the library, so the source code of your game remains your own. The other terms of the GPL still apply to libgit2 itself, for example if you change it or pass on the library as a separate file. NVGT uses an unchanged version, whose source code is available at https://github.com/libgit2/libgit2. Include the license text with your game. It's in the file 3rd_party_licenses.html that comes with NVGT, together with the notices of the libraries that libgit2 contains.

## Terms
* The working directory is the directory with your files.
* The index, also called the staging area, is the list of files as they will be in the next commit.
* A commit is a saved state of all files, with an author, a time and a message.
* HEAD is the commit that you are currently working on, usually the newest of the current branch.

## Example:
```NVGT
#pragma console
#pragma plugin git2nvgt

void main() {
	// Create a repository with 2 commits in the directory for temporary files.
	string directory = DIRECTORY_TEMP + "git_example_" + random(1, 1000000000);
	git_repository repo;
	if (repo.create(directory) < 0) {
		println("Could not create the repository: " + git_last_error_text());
		return;
	}
	file_put_contents(directory + "/map.txt", "forest\n");
	repo.add("map.txt");
	repo.commit("Alice", "alice@example.com", "Add the forest");
	file_put_contents(directory + "/map.txt", "forest\ncave\n");
	repo.add("map.txt");
	repo.commit("Bob", "bob@example.com", "Add the cave");
	// Show the history, and what each commit changed.
	git_repository_commit_iterator@ history = repo.commit_iterate();
	while (history++) {
		git_repository_commit@ commit = history.commit;
		println(commit.id.substr(0, 7) + ", " + commit.author + ": " + commit.summary);
		if (commit.parent_count > 0) println(repo.commit_diff(commit.get_parent(0), commit));
	}
	repo.close();
}
```
