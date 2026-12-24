# text_entry_speech_flags
These constants choose what is spoken as the user types in an input box.

* textflag_none: nothing is spoken.
* textflag_characters: each character is spoken.
* textflag_words: each word is spoken once it's completed.
* textflag_characters_words: both characters and words are spoken.

## Remarks:
They are used by `audio_form::set_keyboard_echo`, `audio_form::set_default_keyboard_echo` and the `audioform_keyboard_echo` global variable.
