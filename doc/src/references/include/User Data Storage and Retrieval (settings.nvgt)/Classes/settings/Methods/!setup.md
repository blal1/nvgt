# setup
Choose where the settings are stored, and load them if they exist. This makes the object active.

`bool settings::setup(const string company, const string product, const bool local_path, const string format = "ini");`

## Arguments:
* const string company: the name of your company or yourself. This is the main folder for all of your products.
* const string product: the name of your game. This is a folder inside of the company folder.
* const bool local_path: true to save under the current working directory, false to save in the folder that the operating system provides for the settings of programs, which is the application data folder on Windows.
* const string format = "ini": the format of the file, see remarks.

## Returns:
bool: true if the object is ready to use, false if the folder could not be created, or if there is a settings file that can't be read.

## Remarks:
These formats are supported:
* `ini`: a text file that people can edit, settings.ini. A string must not contain line breaks, or the file can't be loaded again, and spaces at its beginning and end are lost. Use another format if you need them.
* `json`: a text file in the JSON format, settings.json.
* `nvgt`: a serialized dictionary, settings.dat. This is not readable as text.

Any other format throws an exception.

If you want another name than "settings", set the `filename` property before you call this. The extension is always that of the format. An `encryption_key` must be set before too.

It is not an error if there is no file yet, or if it is empty. The object is then simply empty.

If there is a file but it is damaged, or it can't be decrypted with the `encryption_key`, this method returns false and the object isn't active. The file is left as it is, so nothing is lost. If you want to start again with empty settings in this case, rename or delete the file and call this method again.
