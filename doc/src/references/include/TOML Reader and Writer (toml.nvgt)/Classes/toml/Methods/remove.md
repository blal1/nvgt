# remove
Remove a key from a section, or remove an entire section.

`bool toml::remove(const string&in section, const string&in key = "");`

## Arguments:
* `const string&in section`: Section name (`""` for root).
* `const string&in key = ""`: Key to delete; leave empty to remove the entire section.

## Returns:
`bool`: `true` if the target key or section was removed, `false` otherwise.
