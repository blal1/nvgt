# save
Serialize and save the JSON object to a file.

`bool json::save(const string&in filename, int indent = 0, int step = -1) const;`

## Arguments:
* `const string&in filename`: The destination file path.
* `int indent = 0`: Number of spaces for indentation (`0` for compact output).
* `int step = -1`: Outwards indentation step (`-1` for default).

## Returns:
`bool`: `true` if the JSON object was non-empty and successfully written to disk, `false` otherwise.
