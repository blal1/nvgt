# uuid_generate_random
Generate a new random UUID.

`uuid uuid_generate_random();`

## Returns:
uuid: the new UUID, which is version 4.

## Remarks:
This is the usual choice when an identifier just needs to be unique, as it reveals nothing about when or where it was made.

## Example:
```NVGT
void main() {
	// Give each installation of a game an identifier that says nothing about the computer.
	uuid id = uuid_generate_random();
	alert("Installation", "Your identifier is " + id.str + ", a UUID of version " + id.version); // Version 4.
}
```
