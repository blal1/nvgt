# encryption_key
The key to encrypt the file with. By default this is empty, and the file is not encrypted.

`string settings::encryption_key;`

## Remarks:
Set this before you call `setup()`, because an existing file is decrypted there. The method `bool set_encryption(const string&in key);` does the same as assigning to this property, and always returns true.

If you give a game that already has unencrypted settings a key, the old file can't be read any more. Use another `filename` in this case.

If the file was saved with another key, `setup()` returns false and leaves the file as it is.
