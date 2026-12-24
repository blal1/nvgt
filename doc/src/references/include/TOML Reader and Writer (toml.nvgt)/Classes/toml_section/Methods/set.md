# set
Store a key/value entry in this section.

`bool toml_section::set(const string&in key, const var&in value);`

## Arguments:
* `const string&in key`: Key name.
* `const var&in value`: Value to store (string, integer, float/double, bool, or `json_array`).

## Returns:
`bool`: `true` if stored, `false` if the key is an empty string or the value is a `var` that contains nothing. An empty string is a valid value.
