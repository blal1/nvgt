# Virtual Dialogs
This include provides the usual message, question and input dialogs as audio forms inside the game window, instead of the dialogs of the operating system.

`#include "virtual_dialogs.nvgt"`

## Example
```NVGT
#include "virtual_dialogs.nvgt"

void main() {
	show_window("Virtual dialogs");
	int choice = virtual_question("Welcome", "Do you want to tell us your name?", true);
	if (choice == 1) {
		string name = virtual_input_box("Name", "Enter your name");
		if (!name.empty()) virtual_alert("Hello", "Hello, " + name + "!");
	} else if (choice == 2) virtual_alert("Welcome", "As you like.");
	else virtual_alert("Welcome", "You canceled the question.");
}
```

## Remarks:
There is a function for each dialog:
* `virtual_alert`: a message with an OK button.
* `virtual_question`: a question with the buttons yes and no.
* `virtual_message_box`: a message with buttons of your choice.
* `virtual_input_box`: asks for a line of text.
* `virtual_info_box`: a longer text that can be read line by line.

The `virtual_dialogs` class has the same dialogs as methods.

They work in the same way as the built-in functions `alert`, `question`, `message_box`, `input_box` and `info_box`. Use them if the game must keep the keyboard focus, for example in full screen, or if the dialogs should speak with the voice chosen in the game. Because they are made with `audio_form`, they speak through the screen reader or the `tts` object of speech.nvgt.

The user moves between the buttons with tab or the arrow keys, and presses enter or space. Escape always closes the dialog.

If there is no game window, one is created for the dialog and destroyed afterwards. If the window is hidden, it's shown during the dialog.

The functions block your program until the dialog is closed. To keep something running meanwhile, such as a network connection or a `touch_gesture_manager`, assign a function to `audioform_default_background_callback` before you open the dialog.

`virtual_input_box` doesn't open the on-screen keyboard of a phone. Use the built-in `input_box` there.
