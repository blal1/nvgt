# TOML Reader and Writer (toml.nvgt)
This include provides the `toml` and `toml_section` classes to parse, query, modify, and serialize TOML configuration files.

## Supported TOML Features
- Basic strings with backslash escapes (`\"`, `\\`, `\n`, `\r`, `\t`, `\b`, `\f`) and single-quoted literal strings (`'...'`).
- Signed integers (including TOML `_` digit separators) and floating-point numbers.
- Booleans (`true` / `false`).
- Inline and multi-line arrays (represented as `json_array` inside `var@`).
- Sections and dotted subsections (`[section]`, `[section.subsection]`) and `#` comments.
