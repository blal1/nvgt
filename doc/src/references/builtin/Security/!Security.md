# Security
This section contains the functions for encryption, hashes, checksums, one-time passwords, the identification of computers and the detection of some cheating tools.

Before you use them, it is important to know what each one can do for you.

* Encryption (string_aes_encrypt, the asset_encryptor stream, and packs created with a key) hides data from anyone who doesn't have the key. It doesn't prove that the data was not modified: none of these detects a modification reliably.
* Authenticated encryption (string_encrypt_authenticated) hides data and also detects a wrong key and any modification. Use it for new data, such as saved games.
* A signature (ed25519_sign) proves that data comes from you and was not modified. The game only needs the public key, with which nobody can sign anything, so unlike an encryption key it can be found without harm. Use it for updates, downloaded packs and messages of the developer.
* A hash such as string_hash_sha256 identifies data. If two files have the same SHA-256 hash, they are the same. But anyone can compute a hash, so a hash stored next to the data doesn't prevent anybody from changing both.
* A checksum such as crc32 only detects accidents, for example a damaged file.
* random_bytes gives numbers that can't be guessed, for keys and codes. The random function and the random generator classes are for gameplay only.

## Keys in your game:
If your game can decrypt a file, then everything that is needed to decrypt it is on the computer of the player, including the key. Compiling the script, splitting the key into pieces or computing it when the game starts makes it longer to find, but doesn't change this. So encryption in a game that runs on the player's computer keeps curious people away from your sounds and your saved games, and nothing more. Don't put in your game a secret that would cause real harm if it was found, such as the password of a server or of an email account.

What must not be cheated with, such as the money of the players of an online game, has to be stored and checked by a server that you control.

## Passwords of players:
If you write an online game with accounts, the server should not store passwords, and neither encrypting them nor passing them to one of the string_hash functions is enough. These hashes are designed to be fast, so somebody who steals the list can try billions of common passwords. Adding a random salt prevents the use of precomputed lists and hides the fact that two players have the same password, but does not make each try slower.

Use password_hash, which is made for passwords, when an account is created, store its result, and call password_verify when the player logs in. The password must also be protected on its way to the server: the network class doesn't encrypt what it sends, whereas an address that starts with https does.

## If you come from BGT:
The bgt_compat.nvgt include provides string_encrypt, string_decrypt, file_encrypt, file_decrypt, string_hash, file_hash and generate_computer_id, so that older scripts compile. They call the functions of this section, and can't read data that was encrypted by BGT, nor do they return the identifiers of computers that BGT returned. For new scripts, use string_encrypt_authenticated and the string_hash functions directly.

The page Registration Keys and Protecting a Game explains how to use all of this in a game that you sell.
