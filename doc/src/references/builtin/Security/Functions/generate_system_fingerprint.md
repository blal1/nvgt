# generate_system_fingerprint
Generate an identifier for the current computer.

`string generate_system_fingerprint(const string&in application_id = "");`

## Arguments:
* const string&in application_id = "": a text that is mixed into the result, so that different applications obtain different identifiers on the same computer.

## Returns:
string: an identifier of 64 characters, which are digits, letters and sometimes null characters.

## Remarks:
In a new game, use generate_system_id instead, which is better at telling computers apart. This function remains for games that already store its results, and its algorithm doesn't change.

The identifier is a hash of application_id and of the following information:
* Windows: the amount of memory, the environment variables that describe the processor, the manufacturer of the processor, and the serial number of drive C, which changes when the drive is formatted.
* macOS: the amount of memory, the number of processor cores, and a part of the serial number of the computer.
* Linux: the amount of memory, the manufacturer of the processor if it isn't an ARM processor, and the name of the computer.
* Android: the amount of memory and the name of the system, which is usually the same on all phones.
* iOS: the amount of memory and the number of processor cores.

The same computer gives the same result each time, until one of these things changes. So a player who adds memory or reinstalls the system will look like a new computer. The amount of memory is the one that the system can use, in megabytes, so an update of the firmware or of the Linux kernel can change it slightly. If you use this to register your game, plan a way for such players to register again.

It isn't unique either. On Android and iOS, phones of the same model usually give the same result, so don't use it there for a license or a ban. Two computers of the same model whose disks were copied from the same image can also give the same result.

On Windows, the result is different if the program that starts the game changes the environment variables whose names begin with PROCESSOR_, or NUMBER_OF_PROCESSORS. The x64 and the ARM64 version of a game have different results on the same computer.

About half of all results contain one or more null characters, that is characters with the code 0. Comparing and hashing the text in NVGT works, but other programs, a text field or the clipboard may cut it off there. Convert it with string_to_hex or string_hash_sha256 before you show, send or store it.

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
