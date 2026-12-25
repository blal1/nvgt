# Environment
This section contains everything that tells your script where it is running, and that lets it communicate with the system around it.

* The system: PLATFORM and the system_is properties, such as system_is_windows or system_is_mobile, tell you which system the game runs on. Use them for what really differs, for example to mention gestures instead of keys on a phone.
* The computer: PROCESSOR_COUNT helps you to decide how many threads are useful, and system_power_info tells you whether the device runs on its battery.
* The user: get_preferred_locales returns the languages that the user prefers, so that your game can start in the right one.
* The command line: ARGS contains the arguments that were given to the program.
* The working directory: cwdir returns the directory from which relative paths start, and chdir changes it.
* Environment variables: these are named texts that the system and other programs share. You can read them, test if they exist and change them for your own program and those that it starts.
* Other programs and libraries: the process class runs a program and reads its output, and the library class calls the functions of a shared library, such as a DLL on Windows.

The folders in which a game should store its files are described in the Filesystem section.

Not everything here is worth asking for. The name of the computer and the address of its network adapter, system_node_name and system_node_id, identify a person. Don't send them anywhere or write them to a log without telling your players.

## Example:
```NVGT
void main() {
	string text = "You are using " + PLATFORM + " with " + PROCESSOR_COUNT + " processor cores.";
	string[]@ languages = get_preferred_locales();
	if (languages.length() > 0) text += " Your preferred language is " + languages[0] + ".";
	if (system_is_mobile) text += " Swipe to move.";
	else text += " Use the arrow keys to move.";
	alert("Your system", text);
}
```
