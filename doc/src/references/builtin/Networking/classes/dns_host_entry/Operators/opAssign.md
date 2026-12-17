# opAssign
Assign another DNS host entry to this one.

`dns_host_entry& dns_host_entry::opAssign(const dns_host_entry&in e);`

## Arguments:
* const dns_host_entry&in e: the DNS host entry to copy.

## Returns:
dns_host_entry&: a reference to this entry after assignment.

## Remarks:
This operator copies all data from another dns_host_entry, including the hostname, aliases, and IP addresses.

## Example:
```nvgt
void main() {
	dns_host_entry original = dns_resolve("nvgt.dev");
	dns_host_entry copy;
	copy = original;
	alert("Copied hostname", copy.name);
}
```
