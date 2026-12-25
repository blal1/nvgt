# last_error_code
These are the values that `get_last_error()` can return.

* LAST_ERROR_CANCELED (-12): the user canceled, for example an input box.
* LAST_ERROR_NONE (0): there was no error.
* LAST_ERROR_UNKNOWN (1): the function failed for a reason that has no code. Read `get_last_error_text()`.
* LAST_ERROR_INVALID_ARGUMENT (2): an argument has a value that the function can't use.
* LAST_ERROR_INVALID_STATE (3): this isn't possible at the moment, for example because the object is already in use.
* LAST_ERROR_NOT_SUPPORTED (4): the system or NVGT can't do this.
* LAST_ERROR_OUT_OF_MEMORY (5): there isn't enough memory.
* LAST_ERROR_NOT_FOUND (6): the file, the folder, the pack's file or another thing doesn't exist.
* LAST_ERROR_ALREADY_EXISTS (7): something with this name exists already.
* LAST_ERROR_ACCESS_DENIED (8): the user or the program doesn't have the right to do this.
* LAST_ERROR_IN_USE (9): another program or another part of the game is using the file or the port.
* LAST_ERROR_NOT_EMPTY (10): the folder still contains something.
* LAST_ERROR_INVALID_PATH (11): the path isn't valid, or it leads to a folder where a file is needed or the other way around.
* LAST_ERROR_DISK_FULL (12): there is no space left on the disk.
* LAST_ERROR_READ (13): reading failed.
* LAST_ERROR_WRITE (14): writing failed.
* LAST_ERROR_INVALID_DATA (15): the data is damaged or has another format than expected.
* LAST_ERROR_DECRYPTION (16): the key is wrong, or the encrypted data is damaged.
* LAST_ERROR_TIMEOUT (17): it took too long.
* LAST_ERROR_HOST_NOT_FOUND (18): the name of the host is unknown, or there is no internet connection.
* LAST_ERROR_CONNECTION_FAILED (19): the host can't be reached or refuses the connection.
* LAST_ERROR_CONNECTION_LOST (20): the connection ended unexpectedly.
* LAST_ERROR_TLS (21): a secure connection isn't possible, for example because of an invalid certificate.
* LAST_ERROR_NETWORK (22): another problem of the network, or a refusal by the server.
* LAST_ERROR_AUDIO_DEVICE (23): the audio device can't be used.

## Remarks:
Later versions may add codes, and may give a more precise one to an error that is LAST_ERROR_UNKNOWN today. Always handle codes that you don't know, for example by showing `get_last_error_text()`.

The same problem can have a different code on another system. For example, opening a folder as if it were a file is reported as LAST_ERROR_ACCESS_DENIED on Windows.
