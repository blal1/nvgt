# dns_resolve
Look up the name, aliases and addresses of a host.

`dns_host_entry dns_resolve(const string&in address);`

## Arguments:
* const string&in address: a host name such as `nvgt.dev`, or an IP address to look up the name of.

## Returns:
dns_host_entry: the host's entry.

## Remarks:
This blocks until the lookup completes and throws an exception if the host isn't found. See dns_host_entry for an example.

## Example:
```NVGT
void main() {
	string host = input_box("Look up", "Host name", "localhost");
	if (host.empty()) return;
	try {
		dns_host_entry entry = dns_resolve(host);
		string text = "Name: " + entry.name;
		spec::ip_address[]@ addresses = entry.get_addresses();
		for (uint i = 0; i < addresses.length(); i++) text += "\nAddress: " + addresses[i];
		alert(host, text);
	} catch {
		alert(host, "The host could not be found.");
	}
}
```
