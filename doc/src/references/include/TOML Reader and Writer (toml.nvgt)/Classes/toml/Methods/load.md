# load
Load TOML data from a file or active datastream.

1. `bool toml::load(const string&in filename);`
2. `bool toml::load(datastream@ f);`

## Arguments:
* `const string&in filename`: Path to the TOML file to read.
* `datastream@ f`: Active input datastream ready to be read.

## Returns:
`bool`: `true` if the TOML data was loaded, `false` if the file could not be opened or the stream is not active.

## Remarks:
This works like `loads()`, so a file that contains no valid TOML is no error.
