# raw_speak
Speak text with the screen reader or the `tts` object, without the additional steps of `speak()`.

`void raw_speak(string text, bool interrupt);`

## Arguments:
* string text: the text to speak.
* bool interrupt: whether to interrupt speech that is still in progress.

## Remarks:
`speak()` calls this function after it has stored the text in `speechbuff`, called the text processing callback, sent the text to the braille display and split up very long text. Use `speak()` unless you want to skip these steps.

While the dialog of `tts_config()` is open with its main_config argument set to true, this function first applies the settings that are selected in the dialog, so that the player hears them.
