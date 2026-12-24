# get
Fetch a value from this section.

`var@ toml_section::get(const string&in key, var@ def = null) const;`

## Arguments:
* `const string&in key`: The key to fetch.
* `var@ def = null`: The value to return if the key does not exist.

## Returns:
`var@`: The value if found, or `def` otherwise.
