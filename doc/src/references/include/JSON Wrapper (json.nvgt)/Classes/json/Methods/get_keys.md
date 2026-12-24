# get_keys (keys)
List all top-level keys.

`string[] json::get_keys() const property;`

## Returns:
`string[]`: An array containing all top-level keys.

## Remarks:
As this is a property, use it as `my_json.keys`. It does not include keys from nested objects; use `keys_recursive` for that.

The keys are sorted alphabetically, with capital letters before small ones, and not in the order you added them.
