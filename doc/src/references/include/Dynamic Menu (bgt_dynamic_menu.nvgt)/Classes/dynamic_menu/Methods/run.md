# run
Runs the menu until the user chooses an item or leaves.

`int dynamic_menu::run(string intro, bool is_intro_tts);`

## Arguments:
* string intro: the text to speak or sound file to play first, or an empty string for nothing.
* bool is_intro_tts: true if the intro is text, false if it's a sound file.

## Returns:
int: the position of the chosen item, starting from 1, 0 if the user pressed escape, or -1 if there was an error.

## Remarks:
Nothing else in your program happens in the meantime, except for the function set with `set_callback`. If that returns something other than 0, the menu closes and this method returns the same value.

The possible errors are that the menu has no items, that it's already running, that a sound can't be loaded, or that a text can't be spoken. The latter happens if the speech mode is set to a screen reader and none is running.
