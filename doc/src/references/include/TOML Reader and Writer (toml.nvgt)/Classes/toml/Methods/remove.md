# remove
Remove a key from a section, or remove an entire section.

`bool toml::remove(const string&in section, const string&in key = "");`

## Arguments:
* `const string&in section`: Section name (`""` for root).
* `const string&in key = ""`: Key to delete; leave empty to remove the entire section.

## Returns:
`bool`: `true` if the target key or section was removed, `false` otherwise.

## Remarks:
Don't remove the root section as a whole if you want to add keys to it later. It would be created again after the other sections, so when the text is loaded again, its keys would belong to the last of them. Remove its keys one by one instead.
