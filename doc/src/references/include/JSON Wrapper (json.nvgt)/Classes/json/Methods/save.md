# save
Serialize and save the JSON object to a file.

`bool json::save(const string&in filename, int indent = 0, int step = -1) const;`

## Arguments:
* `const string&in filename`: The destination file path.
* `int indent = 0`: How many spaces to indent the lines by. If 0, everything is written on a single line.
* `int step = -1`: How many spaces each nested level adds. If -1, the same as indent.

## Returns:
`bool`: `true` if the JSON object was written, `false` if it has no keys or the file could not be opened.

## Remarks:
An object without any keys is never saved, so the file keeps its old contents in this case.
