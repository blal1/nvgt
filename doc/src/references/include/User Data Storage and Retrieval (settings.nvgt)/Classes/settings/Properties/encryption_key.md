# encryption_key
The key to encrypt the file with. By default this is empty, and the file is not encrypted.

`string settings::encryption_key;`

## Remarks:
Set this before you call `setup()`, because an existing file is decrypted there. The method `set_encryption(key)` does the same as assigning to this property.

If you give a game that already has unencrypted settings a key, the old file can't be read any more. Use another `filename` in this case.

A wrong key is not reported as an error in the ini and nvgt formats: `setup()` returns true, the object is empty, and the next change replaces the file. In the json format, `setup()` throws an exception.
