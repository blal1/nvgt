# loads
Load JSON object data from a string.

`bool json::loads(const string&in str);`

## Arguments:
* `const string&in str`: The JSON data string to parse.

## Returns:
`bool`: `true` if the string was parsed into a JSON object successfully, `false` otherwise.

## Remarks:
If this fails, the object keeps the data it had before.
