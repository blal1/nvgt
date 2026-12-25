# to_string
Get the settings as a string in one of the formats.

`string layered_configuration::to_string(const string&in format) const;`

## Arguments:
* const string&in format: "ini", "properties", "json" or "xml".

## Returns:
string: what save would write to a file.

## Remarks:
An exception is thrown if a setting can't be represented in the format, rather than writing something that would be read differently:
* ini: a value can't contain line breaks. A key can't contain an equals sign, and its last part can't begin with a semicolon, a number sign or a bracket.
* properties: a key can't contain a colon, an equals sign, a backslash or line breaks, or begin with a number sign or an exclamation mark.
* json: a key can't have a value and be a section or an array at the same time, such as "audio" and "audio.volume". The largest index is 65535, and missing ones become null.
* xml: every part of a key must be a valid name that consists of letters, digits, hyphens and underscores and doesn't begin with a digit or hyphen. The indexes of an array must begin at 0 without a gap, and an array with one element is read back without an index.
