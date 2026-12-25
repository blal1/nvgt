# asset_encryptor
Encrypts everything it receives and writes the result to the connected stream.

1. `asset_encryptor();`
2. `asset_encryptor(datastream@ stream, string&in key, const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments (2):
* datastream@ stream: the stream to connect to, which must be one that can be written.
* string&in key: the key, which must not be empty.
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Remarks:
This stream can only be written. It has all the functions of the datastream class, which documents them, but it has no position, so seeking doesn't work and `write()` returns 0 even when it succeeds. Check the good property instead.

A stream created without arguments has to be opened with its open function, which takes the same arguments as the second constructor. If the stream you give can't be used, the constructor throws an exception and open returns false.

Close this stream before the stream it is connected to.

This is the encryption that packs use when you give a key to `pack_file::create()`. What it does exactly:
* The cipher is XChaCha20, with a new random nonce of 24 bytes for each stream. Encrypting the same data twice with the same key therefore gives a different result.
* The result is 28 bytes longer than the data: the nonce, then an encrypted mark of 4 bytes that lets asset_decryptor recognize a wrong key.
* The 256-bit key of the cipher is a single BLAKE2b hash of your key. This is quick to compute, so a short password can be guessed by trying many of them. Use a long random key, or the result of password_derive_key.
* The data is not authenticated. Somebody who doesn't know the key can't read it, but can change bytes in it, and asset_decryptor won't notice.

A key that is written in your script is part of your compiled game, and a determined person can extract it. Encryption keeps casual players out of your files, no more than that.

Both the constructor and open throw an exception if the key is empty.

## Example:
```NVGT
void main() {
	datastream output;
	asset_encryptor encryptor(output, "Use a long random key here");
	encryptor.write("The treasure is under the bridge.");
	encryptor.close();
	alert("Encrypted size", output.str().length()); // Displays 61: 33 bytes of text and 28 more.
	output.seek(0);
	asset_decryptor decryptor(output, "Use a long random key here");
	alert("Decrypted", decryptor.read());
}
```
