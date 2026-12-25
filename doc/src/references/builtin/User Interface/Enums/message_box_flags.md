# message_box_flags
This is an enumeration of possible flags to be passed to `message_box()`, `alert()` and `question()`.

* MESSAGE_BOX_ERROR: the message box should act like an error dialog.
* MESSAGE_BOX_WARNING: the message box should act like a warning dialog.
* MESSAGE_BOX_INFORMATION: the message box should act like an informative dialog.
* MESSAGE_BOX_BUTTONS_LEFT_TO_RIGHT: arrange the buttons in the dialog from left to right.
* MESSAGE_BOX_BUTTONS_RIGHT_TO_LEFT: arrange the buttons from right to left in the message box.

## Remarks:
Combine flags with the | operator. The first three usually decide which icon is shown and which sound the system plays, depending on the platform. Only use one of them at a time.

The buttons are arranged from left to right by default on Windows and MacOS. This is also the order in which the tab key goes through them. On Windows, `alert()` and `question()` always use the order of the system, so the last two flags have no effect on them. On Linux, they never have an effect.

`input_box()` and `info_box()` also have an argument for flags, but these dialogs have no options, so it is ignored.

## Example:
```NVGT
void main() {
	alert("Error", "The sounds folder is missing.", false, MESSAGE_BOX_ERROR);
	int answer = question("Warning", "Your progress will be lost. Continue?", false, MESSAGE_BOX_WARNING | MESSAGE_BOX_BUTTONS_LEFT_TO_RIGHT);
	alert("Result", answer == 1 ? "Continuing" : "Stopped", false, MESSAGE_BOX_INFORMATION);
}
```
