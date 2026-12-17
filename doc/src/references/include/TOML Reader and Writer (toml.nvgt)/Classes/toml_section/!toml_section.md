# toml_section
Represents a single section (table) inside a `toml` document, preserving key insertion order.

## Properties
* `string name`: The section name (`""` for the root table).
* `dictionary data`: Underlying key-to-`var@` storage.
* `string[] keys` (read-only property): Ordered list of key names in this section.
