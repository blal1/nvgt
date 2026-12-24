# uuid_namespace_url
Get the standard namespace for creating UUIDs from URLs.

`uuid uuid_namespace_url();`

## Returns:
uuid: the URL namespace, `6ba7b811-9dad-11d1-80b4-00c04fd430c8`.

## Example:
```NVGT
void main() {
	uuid id = uuid_create_from_name(uuid_namespace_url(), "https://nvgt.dev/");
	alert("UUID of a web address", id.str);
}
```
