# TOML Reader and Writer (toml.nvgt)
This include provides the `toml` and `toml_section` classes to parse, query, modify, and serialize TOML configuration files.

## Supported TOML Features
- Basic strings with backslash escapes (`\"`, `\\`, `\n`, `\r`, `\t`, `\b`, `\f`) and single-quoted literal strings (`'...'`).
- Signed integers (including TOML `_` digit separators) and floating-point numbers.
- Booleans (`true` / `false`).
- Inline and multi-line arrays (represented as `json_array` inside `var@`).
- Sections and dotted subsections (`[section]`, `[section.subsection]`) and `#` comments.

## Unsupported TOML Features
Dates and times, inline tables (`{ ... }`), multi-line strings, hexadecimal, octal and binary numbers, and `\u` escapes are not supported, and arrays of tables (`[[section]]`) are merged into one section, in which later values replace earlier ones. Values that can't be parsed are skipped, so loading a file that uses these features and saving it again loses data. Comments are not kept either.
