# check_shortcuts
Checks whether the user is pressing the shortcut of one of the controls, and focuses that control if so.

`bool audio_form::check_shortcuts(bool for_subform = false);`

## Arguments:
* bool for_subform = false: if this is true, the control is focused silently.

## Returns:
bool: true if a shortcut was pressed, false otherwise.

## Remarks:
`monitor` calls this for the form and its visible subforms, so you rarely need it. It's useful for forms that aren't being monitored at the moment. The example for `set_subform` uses it so that the shortcuts of every settings page work, even those of pages that aren't displayed.
