# audioform_letter_key
Finds the key that types a letter in the keyboard layout of the user.

`int audioform_letter_key(int key);`

## Arguments:
* int key: the key code of the letter, from `KEY_A` to `KEY_Z`.

## Returns:
int: the code of the key that types this letter, or the key that was passed if no key does or if it isn't the code of a letter.

## Remarks:
Key codes are positions on a US keyboard. On a French keyboard, the key with the code `KEY_Q` types an a, so `audioform_letter_key(KEY_A)` returns `KEY_Q` there. Forms use this function for their shortcuts and for commands such as control+a. Use it for commands of your own that are named after a letter, but not for keys that are chosen for their position, such as W, A, S and D for walking.

In layouts without Latin letters, such as Cyrillic and Greek ones, letters are where a US keyboard has them.

The user can switch to another layout at any time, so call the function whenever you check the key rather than storing the result.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Example");
	wait(50); // Give screen readers time to speak the window title.
	speak("Press control and the letter q to quit.");
	while (true) {
		wait(5);
		if ((key_down(KEY_LCTRL) or key_down(KEY_RCTRL)) and key_pressed(audioform_letter_key(KEY_Q))) return;
	}
}
```
