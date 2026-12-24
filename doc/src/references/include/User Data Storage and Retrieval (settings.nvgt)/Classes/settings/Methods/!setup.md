# setup
Choose where the settings are stored, and load them if they exist. This makes the object active.

`bool settings::setup(const string company, const string product, const bool local_path, const string format = "ini");`

## Arguments:
* const string company: the name of your company or yourself. This is the main folder for all of your products.
* const string product: the name of your game. This is a folder inside of the company folder.
* const bool local_path: true to save under the current working directory, false to save in the folder that the operating system provides for the settings of programs, which is the application data folder on Windows.
* const string format = "ini": the format of the file, see remarks.

## Returns:
bool: true if the object is ready to use, false if the folder could not be created or an existing file could not be read.

## Remarks:
These formats are supported:
* `ini`: a text file that people can edit, settings.ini. Line breaks in strings are not safe, so use another format if a string may contain one.
* `json`: a text file in the JSON format, settings.json.
* `nvgt`: a serialized dictionary, settings.dat. This is not readable as text.

Any other format throws an exception.

If you want another name than "settings", set the `filename` property before you call this. The extension is always that of the format. An `encryption_key` must be set before too.

It is not an error if there is no file yet, or if it is empty. The object is then simply empty.

If the file is damaged or the encryption key is wrong, this returns false and the object doesn't become active, so the player's file is not replaced. If you want to start again with new settings in this case, delete or rename the file first.
