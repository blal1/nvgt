# generate_system_id
Generate an identifier for the current computer or phone, from the one that its system or manufacturer gave it.

`string generate_system_id(const string&in application_id = "");`

## Arguments:
* const string&in application_id = "": a text that is mixed into the result, so that different applications obtain different identifiers on the same computer.

## Returns:
string: an identifier of 64 characters, which are digits and the lowercase letters a to f, or an empty string if the system doesn't have an identifier.

## Remarks:
Use this function in a new game. In comparison with generate_system_fingerprint, it tells phones of the same model apart, it doesn't change when somebody adds memory or replaces the processor, and the result contains no special characters. The results of the two functions have nothing in common, so a game that already stores fingerprints has to continue with generate_system_fingerprint, or register its players again.

The result is a SHA-256 hash of application_id and of the following identifier, which can't be found out from the result:
* Windows: the MachineGuid that Windows creates when it is installed, together with the UUID that the manufacturer stored in the firmware. It changes when Windows is installed again or the mainboard is replaced.
* macOS: the hardware UUID of the computer. Installing the system again doesn't change it.
* Linux: the content of the file /etc/machine-id, which is created when the system is installed.
* Android: the ANDROID_ID. It survives the removal of the game, but changes when the phone is reset. Since Android 8, it is different for each user of the phone, and for apps that were signed with different keys. So a game that you run from source in the NVGT app has another result than the same game after you compiled and signed it, and changing your signing key changes the results of all players. No permission is needed.
* iOS: the identifierForVendor. It is the same for all apps of one developer, and changes when the player removes the last of them and installs one again.

Computers can still have the same result. This is the case for Linux systems that were copied from an image which already contained a machine-id, for example virtual machines. On Windows, it only happens if the UUID in the firmware is the same or missing as well.

If the result is an empty string, treat the computer as unknown. Don't register or ban it, because every other computer without an identifier has the same empty string. This is common in Linux containers.

Two systems on one computer, such as Windows and Linux, have different results.

Don't rely on it as a protection. The function runs on the computer of the player, who can change the identifier or modify the game. It is not a secret either, so it must not be used as an encryption key or as a password.

It identifies a person's computer, so tell your players if your game sends it to a server. Always pass an application_id, so that the identifier can't be compared with those of other games. The app stores have rules about this too. Apple, for example, asks you to declare in the privacy information of an app that it collects a device ID.

## Example:
```NVGT
void main() {
	string id = generate_system_id("my_company/my_game");
	if (id.empty()) {
		alert("Unknown", "This system doesn't have an identifier.");
		return;
	}
	alert("The identifier of this computer is", id);
	bool same = id == generate_system_id("my_company/another_game");
	alert("Another game would have the same one", same ? "yes" : "no"); // Displays no.
}
```
