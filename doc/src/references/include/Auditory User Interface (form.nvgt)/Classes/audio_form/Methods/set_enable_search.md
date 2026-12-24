# set_enable_search
Sets whether the user can search an input box or list with control+f, F3 and shift+f3.

`bool audio_form::set_enable_search(int control_index, bool enabled);`

## Arguments:
* int control_index: the index of the control.
* bool enabled: can the user search?

## Returns:
bool: true on success, false otherwise.

## Remarks:
This is allowed by default for lists and multiline input boxes. Single line input boxes can't be searched by the user. The `search` method works in any case.
