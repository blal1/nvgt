# set
Set a value in the JSON object.

1. `bool json::set(const string&in key, const var&in value);`
2. `bool json::set(const string&in key, json@ value);`

## Arguments:
* `const string&in key`: The key to set.
* `const var&in value` / `json@ value`: The value or nested `json` wrapper to store.

## Returns:
`bool`: `true` if the value was written, `false` if a null `json@` handle was passed.
