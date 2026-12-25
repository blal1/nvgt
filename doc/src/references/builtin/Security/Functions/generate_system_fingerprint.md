# generate_system_fingerprint
Generate an identifier for the current computer.

`string generate_system_fingerprint(const string&in application_id = "");`

## Arguments:
* const string&in application_id = "": a text that is mixed into the result, so that different applications obtain different identifiers on the same computer.

## Returns:
string: an identifier of 64 characters.

## Remarks:
The identifier is a hash of the following information: the amount of memory, a description of the processor, an identifier of the system disk, and application_id. On Windows, the disk is identified by the serial number of drive C, which changes when the drive is formatted. On Linux, the name of the computer is used instead.

The same computer gives the same result each time, until one of these things changes. So a player who adds memory or reinstalls the system will look like a new computer. If you use this to register your game, plan a way for such players to register again.

It isn't guaranteed to be unique either. Two computers of the same model whose disks were copied from the same image can give the same result.

This function takes the place of generate_computer_id from BGT, but it doesn't return the same identifiers.

The page Registration Keys and Protecting a Game shows how to make a shorter code from the result, and what to think about before you tie a license to a computer.

Don't rely on it as a protection. The function runs on the computer of the player, who can change the information it is based on or modify the game. Also, it is not a secret, so it must not be used as an encryption key or as a password.

It identifies a person's computer, so tell your players if your game sends it to a server. Always pass an application_id, so that the identifier can't be compared with those of other games.

## Example:
```NVGT
void main() {
	string fingerprint = generate_system_fingerprint("my_company/my_game");
	alert("The fingerprint of this computer is", fingerprint);
	bool same = fingerprint == generate_system_fingerprint("my_company/another_game");
	alert("Another game would have the same one", same ? "yes" : "no"); // Displays no.
}
```
