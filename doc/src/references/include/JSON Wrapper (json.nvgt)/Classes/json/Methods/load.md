# loadf / loadds
Load a JSON object from a file or datastream.

1. `bool json::loadf(const string&in filename);`
2. `bool json::loadds(datastream@ d);`

## Arguments (1):
* `const string&in filename`: The path of the JSON file to load.

## Arguments (2):
* `datastream@ d`: An active datastream (such as a `file`) ready to be read.

## Returns:
`bool`: `true` if the JSON object was successfully loaded, `false` if the file or stream could not be read or doesn't contain a valid JSON object. In this case the object keeps the data it had before.
