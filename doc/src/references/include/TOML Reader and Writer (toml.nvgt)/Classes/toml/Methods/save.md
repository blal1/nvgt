# save
Serialize and write the TOML document to a file.

`bool toml::save(const string&in filename, bool indent = true, bool empty_sections = true) const;`

## Arguments:
* `const string&in filename`: Destination file path.
* `bool indent = true`: Indent nested section keys with tabs.
* `bool empty_sections = true`: Include empty sections.

## Returns:
`bool`: `true` if the file was written successfully, `false` otherwise.
