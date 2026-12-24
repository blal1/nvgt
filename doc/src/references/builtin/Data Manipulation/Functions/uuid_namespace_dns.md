# uuid_namespace_dns
Get the standard namespace for creating UUIDs from host names, such as `nvgt.dev`.

`uuid uuid_namespace_dns();`

## Returns:
uuid: the DNS namespace, `6ba7b810-9dad-11d1-80b4-00c04fd430c8`.

## Example:
```NVGT
void main() {
	uuid id = uuid_create_from_name(uuid_namespace_dns(), "nvgt.dev");
	alert("UUID of nvgt.dev", id.str); // The same on every computer.
}
```
