# Spoken Dialogs (dialog.nvgt)

This include provides two functions that present a message to the player and wait until it is dismissed. They suit story text, tutorial messages and cut scenes, where a system message box from `alert()` would pull the player out of the game.

**Important:** This include is not among the ones shipped in the include directory of NVGT. It is located at `extra/includes/dialog.nvgt` in NVGT's source repository. Copy the file to the folder of your project, and the examples on this page will work as they are.

Both functions work the same way while they wait. The enter key, either the main one or the one on the numeric keypad, dismisses the dialog. Any arrow key speaks the text again. Nothing else in your game runs until the dialog is dismissed, although sounds that are already playing continue.

A game window must be open, as no keys can be received without one. The text is spoken with the `speak()` function of `speech.nvgt`, which is included for you, so it goes to the screen reader or to a text to speech voice depending on the user's settings.

## dlg
Speak some text and wait for the player to dismiss it.

`void dlg(string text, bool silent = false);`

### Arguments:
* string text: the text to speak.
* bool silent = false: if true, the text isn't spoken at first. It is still spoken when the player presses an arrow key.

## sound_dlg
Play a sound, optionally speak some text along with it, and wait for the player to dismiss it.

`void sound_dlg(string filename, string text = "");`

### Arguments:
* string filename: the sound to play, for example a recorded line of dialog.
* string text = "": text to speak at the same time. If it is empty, the arrow keys do nothing.

### Remarks:
The dialog doesn't close by itself when the sound ends. Pressing enter earlier stops the sound. The arrow keys repeat only the text, not the sound.

If the sound can't be loaded there is no error, and the dialog waits for enter in silence unless there is text.

## Example

```NVGT
#include "dialog.nvgt"

void main() {
	show_window("The cave");
	string[] story = {
		"You wake up in a dark cave. Press enter to continue, or an arrow key to hear this again.",
		"Somewhere in front of you, water is dripping.",
		"You decide to follow the sound."
	};
	for (uint i = 0; i < story.length(); i++)
		dlg(story[i]);
}
```
