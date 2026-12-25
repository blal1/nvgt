# generate_system_fingerprint_legacy1
Generate an identifier for the current computer with the algorithm of older versions of NVGT.

`string generate_system_fingerprint_legacy1(const string&in application_id = "");`

## Arguments:
* const string&in application_id = "": a text that is mixed into the result, so that different applications obtain different identifiers on the same computer.

## Returns:
string: an identifier of 64 characters, which are digits, letters and sometimes null characters.

## Remarks:
Only use this function if you already have a list of players that were registered with it. Use generate_system_id in a new game.

This one doesn't use the amount of memory and the environment variables that generate_system_fingerprint does, but it includes the addresses of the first two network adapters. This makes it change more often: plugging in a network adapter, connecting to a VPN or changing the order of the adapters can be enough.

The same limits and advice apply as for generate_system_fingerprint.

## Example:
```NVGT
void main() {
	string old_fingerprint = generate_system_fingerprint_legacy1("my_company/my_game");
	string new_fingerprint = generate_system_fingerprint("my_company/my_game");
	alert("The old fingerprint is", old_fingerprint);
	alert("The new fingerprint is", new_fingerprint);
}
```
