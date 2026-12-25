# delete_file
Attempt to remove a file from a pack.

`bool pack::delete_file(const string&in filename);`

## Arguments:
* const string&in filename: the name of the file to be deleted.

## Returns:
bool: true if the file was successfully deleted, false otherwise.

## Remarks:
The pack must be open in append mode. Everything stored after the deleted file is moved, so this is slow for large packs, and it is better to build the pack again if you need to delete many files.

Do not delete files from a pack that is open in create mode. This fails and damages the pack unless the file is the last one in it.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
