# get_keys
List all top-level keys.

`string[] json::get_keys() const property;`

## Returns:
`string[]`: An array containing all top-level keys.

## Remarks:
This property does not include keys from nested objects; use `keys_recursive` for that.
