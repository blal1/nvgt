# Audio Forms
This include creates dialogs that are operated with the keyboard and spoken as by a screen reader: text fields, lists, check boxes, sliders, buttons, tabs and controls of your own. Use it for new scripts. It replaces the older form.nvgt, which stays available for existing ones.

`#include "audio_ui.nvgt"`

Each control is an object. You add it to a form, keep a handle to it, and read its properties. Nothing is drawn on the screen and the mouse isn't used.

* `ui_form`: the dialog itself, which contains the controls and receives the keys.
* `ui_control`: the base class, with what all controls have in common.
* `ui_button`, `ui_checkbox`, `ui_text_field`, `ui_list`, `ui_slider`, `ui_progress` and `ui_label`: the controls.
* `ui_group`: controls that belong together. `ui_tabs` and `ui_page`: pages, of which one is shown at a time.
* `ui_speaker` and `ui_input`: where a form speaks and where it gets its input from. Both can be replaced.

The page Audio Forms Tutorial builds a complete dialog step by step. If you know form.nvgt, read Moving from form.nvgt.

## Example
```NVGT
#include "audio_ui.nvgt"

void main() {
	show_window("My game");
	ui_form f("New player");
	ui_text_field@ name = f.add_text_field("&Name");
	ui_checkbox@ music = f.add_checkbox("Play &music", true);
	ui_button@ ok = f.add_button("&OK", ui_button_default); // Pressed by enter.
	f.add_button("Cancel", ui_button_cancel); // Pressed by escape.
	if (f.run() !is ok) return;
	speak("Welcome, " + name.text + ". The music is " + (music.checked ? "on" : "off"));
	wait(3000);
}
```

## What is spoken
When a control receives the focus, its parts are spoken in the order that Windows screen readers use: label, type, state, value, position, description and shortcut. For example: "Play music, Check Box, Checked, Alt+M". When its value changes, only the new value is spoken. The label of a group or page is spoken when the focus enters it, and the title of the form when it opens.

The first thing spoken after a key press interrupts what is being spoken, and everything else waits for its turn. If a function of yours speaks when a key has been pressed, its words follow those of the control, without cutting them off.

## Keys of every form
* Tab and shift+tab: move to the next or previous control.
* Alt and a letter or digit: use the control whose label has this character behind an ampersand (`&`). It receives the focus. A button is also pressed and a check box changed, unless other controls have the same shortcut.
* Enter: press the focused button, or the default button from any other control. If there is no default button, the focused control is activated.
* Escape, or the back button of Android: press the cancel button.
* Control+tab and control+page down: go to the next page of the tabs. Control+shift+tab and control+page up: go to the previous one.
* Control+f: search in a list or in a text field with several lines. F3 and shift+f3: find the next or previous match.
* Control: stop speech.

The page of each control lists its own keys. Shortcuts and commands such as control+a follow the keyboard layout of the user, so they are where the letters are printed.

## Things to know
* Show a window with `show_window` first. Keys only reach your program while it has a focused window.
* `run` waits until the form is closed. If your game should continue in the meantime, call `update` in its loop instead, which never waits.
* While a form is open, it takes all keys. Check your own keys before you call `update`, or set `on_key`.
* Text and positions are counted in characters as the user perceives them, not in bytes. A letter with an accent or an emoji is one character.
* What your script changes is applied silently and calls none of your functions. Only what the user does is spoken and reported.
* A form that is in use can be changed at any time. If the focused control is removed, hidden or disabled, even by its own function, the next one receives the focus.

## Translation
Everything that a form says by itself passes through `form_text_translator`, which form.nvgt and menu.nvgt also use. With i18n.nvgt, write `@form_text_translator = tr_ui;`. Labels are your own texts, so translate them before you pass them on. New texts that form.nvgt doesn't have include "Dialog", "Group", "Page", "Tab", "Protected", "Multi Line", "Unavailable", "Empty", "%0 of %1", "Not allowed", "Undone", "Redone", "Nothing to undo", "Nothing to redo" and "Maximum length reached". The complete list is in the include itself: each of them is passed to the function `form_text`.
