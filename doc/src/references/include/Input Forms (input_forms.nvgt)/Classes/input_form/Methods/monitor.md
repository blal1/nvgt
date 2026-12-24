# monitor
Handles the form for a moment, without blocking your program.

`dictionary@ input_form::monitor();`

## Returns:
dictionary@: null while the user is still busy, a dictionary with the results once the form has been submitted, or an empty dictionary if the user canceled.

## Remarks:
Call this in a loop with a short `wait` if something else must go on while the form is open. The controls are created during the first call.

After it has returned a dictionary, the next call opens the form again.

A form without any fields returns an empty dictionary at once.

## Example
```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Quick question");
	input_form form("What is 7 times 8?");
	form.add_number_field("answer", "&Answer", -1, true);
	timer t;
	dictionary@ result = null;
	while (@result == null) {
		wait(5);
		if (t.elapsed > 10000) {
			alert("Too late", "The 10 seconds are over.");
			return;
		}
		@result = form.monitor();
	}
	if (form.user_canceled) return;
	alert("Result", int(result["answer"]) == 56 ? "Correct!" : "Wrong, it's 56.");
}
```
