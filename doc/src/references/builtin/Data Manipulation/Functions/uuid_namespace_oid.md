# uuid_namespace_oid
Get the standard namespace for creating UUIDs from ISO object identifiers.

`uuid uuid_namespace_oid();`

## Returns:
uuid: the OID namespace, `6ba7b812-9dad-11d1-80b4-00c04fd430c8`.

## Example:
```NVGT
void main() {
	uuid id = uuid_create_from_name(uuid_namespace_oid(), "2.5.4.3"); // The identifier of the common name in certificates.
	alert("UUID of an object identifier", id.str);
}
```
