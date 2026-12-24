# description
A text that is spoken after the title when the form opens.

`string input_form::description;`

## Remarks:
Use this for short instructions. It's empty by default. The user can't go back to it, so put anything longer or important in a read only field.

## Example
```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Survey");
	input_form form("Survey");
	form.description = "Your answers help us improve the game.";
	form.add_choice_field("rating", "How do you like the game?", {"Very much", "It's fine", "Not at all"});
	form.run();
}
```
