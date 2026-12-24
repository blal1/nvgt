# set_tts_object
A BGT method that chose the voice with which the form spoke. It has no effect in NVGT.

`bool audio_form::set_tts_object(tts_voice@ handle);`

## Arguments:
* tts_voice@ handle: a voice, or null.

## Returns:
bool: always true.

## Remarks:
Forms speak with the `speak` function of speech.nvgt. When no screen reader is in use, this is done by the global `tts` object of that include, so change its voice, rate or volume instead.
