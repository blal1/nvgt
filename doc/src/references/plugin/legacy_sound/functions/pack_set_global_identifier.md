# pack_set_global_identifier
Set the identifier that new pack objects start with (e.g. the first 8-bytes that determine if you have a valid pack or not).

`bool pack_set_global_identifier(const string&in ident);`

## Arguments:
* const string&in ident: the new identifier (see remarks).

## Returns:
bool: true if the identifier was set, false if it is empty.

## Remarks:
* The default pack identifier is "NVPK" followed by 4 NULL bytes.
* Your pack identifier should be 8 characters or less. If it's less than 8 characters, 0s will be added as padding on the end. If it's larger than 8, the first 8 characters will be used.
* This affects pack objects that are created afterwards, not existing ones. Use `pack::set_pack_identifier()` for those.
* A pack file that has a different identifier than the object cannot be opened.
