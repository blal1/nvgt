# asset_decryptor
Decrypts data from the connected stream while you read.

1. `asset_decryptor();`
2. `asset_decryptor(datastream@ stream, const string&in key, const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments (2):
* datastream@ stream: the stream to connect to, which must be one that can be read.
* const string&in key: the key that was given to asset_encryptor.
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Remarks:
This stream can only be read. It has all the functions of the datastream class, which documents them.

A stream created without arguments has to be opened with its open function, which takes the same arguments as the second constructor. If the stream you give can't be used, the constructor throws an exception and open returns false.

Unlike most readers, this one can seek if the stream it is connected to can, so you can go straight to the part of an encrypted file that you need. Positions are those of the decrypted data.

If the key is wrong, or if the data was not written by asset_encryptor, both the constructor and open throw an exception, so catch it if the key comes from somebody else. This only checks the first bytes: data that was damaged or changed further on is decrypted to something wrong without any error.

See asset_encryptor for the details of the encryption and its limits.

## Example:
```NVGT
void main() {
	datastream data;
	asset_encryptor encryptor(data, "right key");
	encryptor.write("secret");
	encryptor.close();
	string encrypted = data.str();
	try {
		asset_decryptor wrong(datastream(encrypted), "wrong key");
	} catch {
		alert("Wrong key", get_exception_info());
	}
	asset_decryptor decryptor(datastream(encrypted), "right key");
	alert("Right key", decryptor.read()); // Displays "secret".
}
```
