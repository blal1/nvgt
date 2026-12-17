# generate_system_fingerprint
Generate a unique identifier for the current computer based on its hardware characteristics.

`string generate_system_fingerprint(const string&in application_id = "");`

## Arguments:
* const string&in application_id: an optional application-specific identifier to make the fingerprint unique to your application (default: empty string).

## Returns:
string: a string containing the generated system fingerprint, or an empty string on failure.

## Remarks:
This function generates an identifier that is unique to the current computer based on various hardware and system characteristics such as CPU information, system memory, and processor details. This fingerprint can be used for purposes such as:
* Software licensing and registration systems
* Device identification
* Preventing unauthorized copying of software between machines

The application_id parameter allows you to generate different fingerprints for different applications on the same machine. This prevents an attacker who discovers one application's fingerprint from using it with another application. It is recommended to use a unique, non-obvious application identifier that is not easily guessable.

The fingerprint may change if significant hardware changes are made to the computer. For a fingerprint that is more stable across hardware changes but includes MAC addresses (which some consider more privacy-sensitive), see `generate_system_fingerprint_legacy1()`.

### Warning
No fingerprinting system is foolproof. A determined attacker with sufficient knowledge and resources may be able to spoof or bypass fingerprint-based protection. This function should be used as one layer of a defense-in-depth approach, not as the sole protection mechanism.

## Example:
```NVGT
void main() {
	string fingerprint = generate_system_fingerprint("my_game_v1");
	if (fingerprint.empty()) {
		alert("Error", "Could not generate system fingerprint");
		return;
	}
	alert("System Fingerprint", fingerprint);
}
```
