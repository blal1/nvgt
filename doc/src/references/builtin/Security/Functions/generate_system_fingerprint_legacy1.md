# generate_system_fingerprint_legacy1
Generate a unique identifier for the current computer using the legacy algorithm that includes MAC addresses.

`string generate_system_fingerprint_legacy1(const string&in application_id = "");`

## Arguments:
* const string&in application_id: an optional application-specific identifier to make the fingerprint unique to your application (default: empty string).

## Returns:
string: a string containing the generated system fingerprint, or an empty string on failure.

## Remarks:
This function generates a system fingerprint using an older algorithm that incorporates the MAC addresses of network adapters, CPU information, and volume serial numbers. This provides a stable identifier that is less likely to change when minor hardware changes are made.

The inclusion of MAC addresses means this fingerprint may be considered more privacy-sensitive since MAC addresses can potentially be linked to a specific device. However, the fingerprint itself is hashed and does not directly expose the MAC address.

For a newer fingerprint algorithm that does not use MAC addresses, see `generate_system_fingerprint()`.

The application_id parameter allows you to generate different fingerprints for different applications on the same machine, preventing cross-application fingerprint reuse.

### Warning
No fingerprinting system is foolproof. A determined attacker with sufficient knowledge and resources may be able to spoof or bypass fingerprint-based protection.

## Example:
```NVGT
void main() {
	string fingerprint = generate_system_fingerprint_legacy1("my_game_v1");
	if (fingerprint.empty()) {
		alert("Error", "Could not generate system fingerprint");
		return;
	}
	alert("System Fingerprint (legacy)", fingerprint);
	
	// Compare with the newer algorithm
	string new_fingerprint = generate_system_fingerprint("my_game_v1");
	alert("New fingerprint", new_fingerprint);
}
```
