# uuid_namespace_x500
Get the standard namespace for creating UUIDs from X.500 distinguished names.

`uuid uuid_namespace_x500();`

## Returns:
uuid: the X.500 namespace, `6ba7b814-9dad-11d1-80b4-00c04fd430c8`.

## Example:
```NVGT
void main() {
	uuid id = uuid_create_from_name(uuid_namespace_x500(), "CN=Sam,O=Example,C=US");
	alert("UUID of a distinguished name", id.str);
}
```
