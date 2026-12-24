# dump
Serialize this section to a TOML string.

`string toml_section::dump(bool head, int indent_size = 0, int indent_head_size = 0, bool empty_sections = true) const;`

## Arguments:
* `bool head`: Whether to begin with a line that contains the name of the section in brackets.
* `int indent_size = 0`: How many tabs to put before each key. This is only used if `head` is true.
* `int indent_head_size = 0`: How many tabs to put before the name of the section.
* `bool empty_sections = true`: If false, a section without keys gives an empty string.

## Returns:
`string`: The section as TOML text.
