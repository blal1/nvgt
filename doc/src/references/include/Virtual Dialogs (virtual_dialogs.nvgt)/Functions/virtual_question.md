# virtual_question
Asks the user a question that can be answered with yes or no.

`int virtual_question(const string title, const string text, const bool can_cancel = false, const int flags = 0);`

## Arguments:
* const string title: the title of the dialog.
* const string text: the question, which is spoken.
* const bool can_cancel = false: should there be a cancel button too?
* const int flags = 0: ignored.

## Returns:
int: 1 for yes, 2 for no, 3 for the cancel button, or -1 if escape was pressed.

## Remarks:
Escape works even if `can_cancel` is false, so don't assume that the result is always 1 or 2.

## Example
```NVGT
#include "virtual_dialogs.nvgt"

void main() {
	show_window("Question");
	if (virtual_question("Delete", "Do you really want to delete this character?") == 1)
		virtual_alert("Delete", "The character is gone.");
}
```
