# yes_no
Asks the user a question that can be answered with yes or no.

`bool yes_no(const string&in prompt, menu@ m = null, string yes = form_text("yes"), string no = form_text("no"));`

## Arguments:
* const string&in prompt: the question.
* menu@ m = null: a menu to use, for example one with your sounds. It must not contain any items. If this is null, a default one is created.
* string yes = form_text("yes"): the text of the item for yes.
* string no = form_text("no"): the text of the item for no.

## Returns:
bool: true if the user chose yes, false if they chose no or pressed escape.

## Remarks:
The question is spoken, and is also the first item of the menu so that the user can hear it again. The answers follow it.

The default answers are "yes" and "no", or their translations if `form_text_translator` is set.

Phrase the question so that no is the safe answer, since escape means no.

## Example
```NVGT
#include "menu.nvgt"

void main() {
	show_window("Question");
	if (yes_no("Do you really want to delete your saved game?")) alert("Result", "Deleted.");
	else alert("Result", "Nothing was deleted.");
}
```
