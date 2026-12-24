# set_link_url
Sets the address of a link.

`bool audio_form::set_link_url(int control_index, string new_url);`

## Arguments:
* int control_index: the index of the link.
* string new_url: the address to open when the link is activated.

## Returns:
bool: true if the address was successfully set, false otherwise.

## Remarks:
The address isn't checked until the user activates the link. See `create_link` for what is accepted.
