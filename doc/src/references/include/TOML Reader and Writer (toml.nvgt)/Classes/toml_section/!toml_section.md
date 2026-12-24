# toml_section
Represents a single section (table) inside a `toml` document, preserving key insertion order.

`toml_section(const string&in name, dictionary data = dictionary());`

## Arguments:
* const string&in name: the name of the section, or an empty string for the root table.
* dictionary data = dictionary(): the initial keys and values. The keys are put in the order in which the dictionary lists them.

## Remarks:
`toml` creates these objects, for example when you call `initialize_section()`. There is no need to construct one yourself.

## Properties
* `string name`: The section name (`""` for the root table).
* `dictionary data`: Underlying key-to-`var@` storage.
* `string[] keys` (read-only property): Ordered list of key names in this section.
