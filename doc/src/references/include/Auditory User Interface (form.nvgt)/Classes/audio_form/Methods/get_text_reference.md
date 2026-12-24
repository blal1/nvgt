# get_text_reference
Returns the text of an input box or status bar without copying or converting it.

`const string& audio_form::get_text_reference(int control_index);`

## Arguments:
* int control_index: the index of the control to retrieve the text from.

## Returns:
const string&: the text of the control, or an empty string if there was an error.

## Remarks:
Unlike with `get_text`, lines are separated by `"\n"`. This is the version of the text to which offsets such as that of `get_text_cursor` apply. It's also the better choice if you look at a long text in every iteration of your loop.
