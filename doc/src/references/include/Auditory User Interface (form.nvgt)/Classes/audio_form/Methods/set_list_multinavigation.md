# set_list_multinavigation
Sets whether the user can move through a list by typing the first characters of an item.

`bool audio_form::set_list_multinavigation(int control_index, bool letters, bool numbers, bool nav_translate = true);`

## Arguments:
* int control_index: the index of the list.
* bool letters: can the user type letters?
* bool numbers: can the user type digits?
* bool nav_translate = true: this currently has no effect.

## Returns:
bool: true if the settings were successfully set, false otherwise.

## Remarks:
Both are allowed by default. Characters typed within a second of each other are combined, so that typing "ca" goes to the next item beginning with ca. Repeating one letter goes through the items beginning with it. The dash and underscore always work.

Turn this off if your program uses letters or digits for something else while the list is focused.
