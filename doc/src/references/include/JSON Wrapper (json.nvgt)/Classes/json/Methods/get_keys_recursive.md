# get_keys_recursive
List all keys recursively.

`string[] json::get_keys_recursive() const property;`

## Returns:
`string[]`: An array containing all keys recursively.

## Remarks:
Nested keys are formatted with dot-separated paths:

> section.subsection.key

You can loop through the returned array and pass each path to the `opCall` operator (`j(path)`) to retrieve its value.
