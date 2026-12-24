# get_keys
List key names in a given section or across all sections.

`string[] toml::get_keys(const string&in name, bool all = false) const;`

## Arguments:
* `const string&in name`: The section name (`""` for the root section).
* `bool all = false`: If `true`, collects keys from every section and ignores the name. The keys don't say which section they are from.

## Returns:
`string[]`: An array containing the matching key names.
