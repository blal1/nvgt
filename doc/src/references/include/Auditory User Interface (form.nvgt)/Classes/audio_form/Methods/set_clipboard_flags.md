# set_clipboard_flags
Sets which clipboard operations the user can carry out in an input box.

`bool audio_form::set_clipboard_flags(int control_index, bool copy, bool cut, bool paste);`

## Arguments:
* int control_index: the index of the input box.
* bool copy: can the user copy with control+c?
* bool cut: can the user cut with control+x?
* bool paste: can the user paste with control+v?

## Returns:
bool: true on success, false otherwise.

## Remarks:
Everything is allowed by default, except that copying and cutting never work in an input box with a password mask.

This is a convenience and not a protection. Some keyboards have a dedicated paste key, which works even if pasting is turned off.
