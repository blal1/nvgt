# get_entry
Get an index entry by its position.

`git_repository_entry@ git_repository::get_entry(uint index);`

## Arguments:
* uint index: the entry index (0-based).

## Returns:
git_repository_entry@: the entry, or null if the index is out of range.
