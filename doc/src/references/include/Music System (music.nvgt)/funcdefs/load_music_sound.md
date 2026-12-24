# load_music_sound
The signature of a function that loads the sound files for a `music_manager`.

`funcdef sound@ load_music_sound(sound@, string);`

## Arguments:
* sound@: the sound object to load the file into. It already plays on the mixer of the manager.
* string: the name of the file, as it was given to `play()` or in the option intro.

## Returns:
sound@: the sound that was passed, or null if the file couldn't be loaded.

## Remarks:
Pass a handle to such a function to `music_manager::set_load_callback()`, whose page has an example.
