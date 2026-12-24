# delete_control
Removes a control from the form.

`bool audio_form::delete_control(int control_index);`

## Arguments:
* int control_index: the index of the control to delete.

## Returns:
bool: true if the control was successfully deleted, false otherwise.

## Remarks:
The other controls keep their indexes, and the index of the deleted control isn't used again. `get_control_count` goes on counting it.

The form no longer has a focused control after this call, whichever control was deleted, and ignores typing until the user presses tab or you call one of the focus methods. Always follow it with a call to `focus` or `focus_silently`.

If you want to bring a control back later, hide it with `set_state` instead.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Deleting controls");
	audio_form f;
	f.create_window("Test", false);
	int bonus = f.create_button("&Claim bonus");
	int close = f.create_button("Close", false, true);
	f.focus(bonus);
	while (!f.is_pressed(close)) {
		wait(5);
		f.monitor();
		if (f.is_pressed(bonus)) { // This bonus can only be claimed once.
			speak("Bonus claimed");
			f.delete_control(bonus);
			f.focus(close);
		}
	}
}
```
