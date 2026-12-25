# form_text_callback
Translates a text that a form says by itself.

`funcdef string form_text_callback(const string&in text);`

## Arguments:
* const string&in text: the English text, in which `%0` stands for a value.

## Returns:
string: the text to use.

## Remarks:
Assign the function to `form_text_translator`. It's called by `form_text`, which replaces `%0` afterwards, so leave it in the text.
