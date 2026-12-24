# system_dns_host_entry
Get the name and addresses of the computer NVGT is running on.

`dns_host_entry system_dns_host_entry();`

## Returns:
dns_host_entry: the entry of this computer.

## Example:
```NVGT
void main() {
	alert("This computer is called", system_dns_host_entry().name);
}
```
