# set
Set a key/value entry inside a TOML section (creating the section if needed).

`bool toml::set(const string&in section, const string&in key, const var&in value);`

## Arguments:
* `const string&in section`: Target section (`""` for root).
* `const string&in key`: Key name.
* `const var&in value`: Value to store (string, integer, float/double, bool, or `json_array`).

## Returns:
`bool`: `true` if stored successfully, `false` if the key is an empty string or the value is a `var` that contains nothing. An empty string is a valid value.
