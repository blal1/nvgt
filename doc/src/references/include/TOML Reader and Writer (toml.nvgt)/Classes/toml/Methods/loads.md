# loads
Parse TOML data from a string.

`bool toml::loads(const string&in str);`

## Arguments:
* `const string&in str`: The TOML text to parse.

## Returns:
`bool`: always `true`.

## Remarks:
Everything the object held before is removed. Lines that can't be parsed are skipped, so this method can't tell you whether the text is valid. Check for the keys that you need instead.
