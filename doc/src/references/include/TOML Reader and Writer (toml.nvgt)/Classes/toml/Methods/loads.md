# loads
Parse TOML data from a string.

`bool toml::loads(const string&in str);`

## Arguments:
* `const string&in str`: The TOML text to parse.

## Returns:
`bool`: `true` if parsing populated at least one section, `false` otherwise.
