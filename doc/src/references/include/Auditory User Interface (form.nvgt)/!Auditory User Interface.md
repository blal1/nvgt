# Auditory User Interface
This include provides the `audio_form` class, which builds dialogs out of familiar controls (text fields, buttons, lists, checkboxes, sliders and so on) that are operated with the keyboard and conveyed by speech. Nothing is drawn on the screen and the mouse isn't used.

`#include "form.nvgt"`

For new scripts, audio_ui.nvgt is recommended instead. Its controls are objects with public properties and callbacks, everything it says can be translated, text is handled by characters, and tabs, undo and controls of your own are supported. This include stays for scripts that use it already, and both can be used together. See Audio Forms and Moving from form.nvgt.

## The life of a form
1. Show a game window with `show_window`, because key presses only reach your program while it has a focused window. `create_window` can do this for you if you pass it a title.
2. Call `create_window` on the form. Until then the form is inactive and every other method fails.
3. Create the controls. Each create method returns the index of the new control, which is how you refer to that control from then on.
4. Call `focus` to choose the control the user starts on.
5. In a loop, call `wait(5)` and `monitor`, then look at the state of the controls, most often with `is_pressed`.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("My game");
	audio_form f;
	f.create_window("New player", false);
	int name = f.create_input_box("&Name");
	int music = f.create_checkbox("Play &music", true);
	int ok = f.create_button("&OK", true); // Pressed by enter.
	int cancel = f.create_button("Cancel", false, true); // Pressed by escape.
	f.focus(name);
	while (true) {
		wait(5);
		f.monitor();
		if (f.is_pressed(cancel)) return;
		if (f.is_pressed(ok)) break;
	}
	alert("New player", f.get_text(name) + ", music " + (f.is_checked(music) ? "on" : "off"));
}
```

## Keys handled by every form
* Tab and shift+tab: move to the next or previous visible control.
* Alt plus a letter or digit: move to the control whose caption has that character after an ampersand (`&`). A shortcut only moves the focus, it doesn't press a button or toggle a checkbox.
* Enter: press the focused button. From a list or an input box, press the primary button instead. In a multiline input box enter normally inserts a new line. Enter does nothing on other types of control.
* Escape: press the cancel button, from anywhere on the form.
* Control: stop speech.

Shortcuts and commands such as control+a follow the keyboard layout of the user, so they are where the letters are printed. In a layout that can't type a Latin letter, such as a Cyrillic one, the letter is where a US keyboard has it.

The keys used by each type of control are listed on the page of the method that creates it, for example `create_input_box` or `create_list`.

## Things to know
* Controls are numbered from 0 in the order in which you create them. Indexes never change, even when a control is deleted.
* A form can have up to 50 controls, not counting deleted ones. Beyond the limit the create methods return -1 and the error is `form_error_window_full`. Larger dialogs can be divided with `create_subform`.
* Methods don't throw exceptions for ordinary mistakes. They return false, -1 or an empty string, and `get_last_error` tells you why.
* The form reads keys with `key_pressed` and `key_repeating`, which by default report each key press only once (see `legacy_input_mode`). If your own code needs a key that the form also uses, such as escape or control, check it before calling `monitor`. Leave `legacy_input_mode` set to true while using subforms: otherwise one press of tab is handled by both the subform and the form containing it.
* The form speaks through the global `speak` function of speech.nvgt, so it uses the screen reader when there is one and the global `tts` voice otherwise. Everything in that include is available to you after including form.nvgt, including the text processing callback that can translate the form's messages.

## Coming from BGT
Most code written for BGT's form.bgt works once the include name is changed. These points differ:
* `set_output_mode` and `set_tts_object` are still there but no longer choose the voice. Set up the global `tts` object and `use_sr` variable of speech.nvgt instead.
* Lists place the cursor on their first item as soon as it's added. Pass false for `focus_if_first` to get BGT's behavior, where nothing is selected until an arrow key is pressed.
* `KEY_LMENU` is called `KEY_LALT`.
* There are new control types (slider, link, tab panel, keyboard area, subform), item IDs, event callbacks, and find and go to dialogs.
