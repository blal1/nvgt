# Text to speech
This section describes the two ways to speak text: through the screen reader that the player is using, and through a text to speech voice that your game controls.

Players who use a screen reader usually prefer it for menus and messages, because it is set to the voice and speed they are used to. A `tts_voice` works for players without a screen reader, and for speech that should be heard separately, such as a character in the game. The `speak()` function of the speech.nvgt include chooses between the two for you.

## Notes on screen reader functions
These functions send speech and braille to the active screen reader, and tell you which screen reader is active and what it supports.

On Windows, macOS and Linux, screen reader output goes through the [Prism](https://github.com/ethindp/prism) library, which is licensed under the Mozilla Public License 2.0 and built into NVGT, so no extra files need to be shipped with your games. Prism talks to the screen reader that is running, such as NVDA, JAWS, ZDSR, System Access, ZoomText or Narrator on Windows, VoiceOver on macOS, and Orca on Linux, falling back to Speech Dispatcher on Linux when Orca isn't available. The screen reader functions never fall back to a plain text to speech engine such as SAPI; use the `tts_voice` object for that.

NVGT looks for the screen reader again when one is started or closed, so you don't have to do anything if the player switches while your game runs. Narrator on Windows is noticed within about 5 seconds.

On Linux, `SCREEN_READER_AVAILABLE` is also true when only Speech Dispatcher can be reached, whether or not Orca is running.

On Android and iOS, `SCREEN_READER_AVAILABLE` is always true, so use `screen_reader_has_speech()` to find out whether TalkBack or VoiceOver is really on. On these systems, braille output is not supported and `screen_reader_is_speaking()` always returns false.

## Coming from BGT
* The screen reader functions no longer take the number of a screen reader. The active one is found automatically, and `screen_reader_detect()` returns its name. There is no library to load or unload.
* `screen_reader_speak()` has an interrupt argument, which replaces the separate function for interrupting. It is true by default.
* `screen_reader_silence()` replaces the function that stopped speech, and `SCREEN_READER_AVAILABLE` tells you whether a screen reader is running.
* The volume of a `tts_voice` uses the same scale as in BGT, from -100 (silent) to 0 (full volume).
* `refresh()` replaces refresh_voice_list(), and there is no active property. Check that `voice_count` is greater than 0 instead.

## Learning more
The cookbook article Speech and Screen Readers in Depth shows how to combine these functions in a game: when to interrupt, how to let the player choose the output, a history of messages, and characters with voices of their own.
