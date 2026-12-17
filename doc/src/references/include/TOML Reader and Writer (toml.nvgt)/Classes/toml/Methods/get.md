# get
Fetch a value from the TOML data given a section and key.

`var@ toml::get(const string&in section, const string&in key = "", var@ def = null);`

## Arguments:
* `const string&in section`: The section name (use `""` for top-level keys, or dotted names like `"game.server"`).
* `const string&in key = ""`: The key to fetch.
* `var@ def = null`: The default value returned if the section or key is not found.

## Returns:
`var@`: The value if found, or `def` otherwise.
