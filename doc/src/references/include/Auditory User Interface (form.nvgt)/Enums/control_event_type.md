# control_event_type
Lists the events that an event callback can receive.

* event_none: no event. This is never sent.
* event_focus: the control is about to receive the focus. The return value is ignored.
* event_list_cursor: the cursor of a list or tab panel has moved. `get_list_position` already returns the new position. Return 1 to put the cursor back.
* event_text_cursor: reserved for the cursor of input boxes. It isn't sent at present.
* event_button: a button is being pressed with space. Return anything but 0 to prevent this.
* event_checkbox: a checkbox is about to be toggled. `is_checked` still returns the old state. Return 1 to keep it.
* event_slider: the user has changed the value of a slider. `get_slider` already returns the new value. Return 1 to put the old one back.

## Remarks:
Events are only sent for actions of the user, not when your program changes a control, except for `event_focus`, which is also sent by the focus methods.

There is no event when a button is pressed with enter, or with escape. This makes `event_button` unsuitable for reacting to buttons: use `is_pressed` for that.

The dictionary passed to the callback contains more information, depending on the event:
* event_focus: `interrupt_previous_speech` and `silent`, two bools describing how the control will be spoken.
* event_list_cursor: `key` is the key that was pressed: `KEY_UP`, `KEY_DOWN`, `KEY_HOME` or `KEY_END`. In a tab panel, left is reported as `KEY_UP` and right as `KEY_DOWN`. If the user typed letters instead, there is no `key`, but `multinav` contains what was typed. `boundary` exists if the user tried to move beyond the first or last item with an arrow key, which is only reported if the list repeats boundary items.
* event_slider: `value` is the new value and `increment` the amount of the change, both doubles. For home and end, `increment` is the same as the limit that was reached.

For `event_list_cursor`, the callback can also store something in the dictionary: if it contains the key `silent`, for example after `args.set("silent", true);`, the form doesn't speak the item and you can speak or play something else.
