# get
Fetch a value from the JSON data.

`var@ json::get(const string&in key, var@ def = null) const;`

## Arguments:
* `const string&in key`: The key to get. This is a key at the top level, use the call operator to get a nested value.
* `var@ def = null`: The default value returned if the key is not found.

## Returns:
`var@`: The value at the key if found, or the default value otherwise.
