# bind_param_name
Get the name of a parameter by index.

`string sqlite3statement::bind_param_name(int index);`

## Arguments:
* int index: the parameter index (1-based).

## Returns:
string: the parameter name including prefix (e.g., ":name"), or an empty string for anonymous parameters (?).
