# workdir
The path to the working directory of the repository, with a slash at the end.

`const string git_repository::workdir;`

## Remarks:
This is the directory that contains your files. It is an empty string if no repository is open, or if you have opened a bare repository, which is one without a working directory.
