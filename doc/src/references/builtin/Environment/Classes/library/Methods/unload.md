# unload
Unloads the currently loaded library.

`bool library::unload();`

## Returns:
bool: true if the library was unloaded successfully, false if no library was loaded.

## Remarks:
After unloading, the library object becomes inactive and any `library_function` handles obtained from this library become invalid. Attempting to call an invalidated function will throw an exception.

It's generally not necessary to manually unload libraries, as they are automatically unloaded when the library object is destroyed.
