# Audio form text functions
Functions of audio_ui.nvgt that are also useful in controls of your own.

1. `int ui_character_count(const string&in text);`
2. `int ui_character_offset(const string&in text, int index);`
3. `int ui_next_character(const string&in text, int position);`
4. `int ui_previous_character(const string&in text, int position);`
5. `string ui_character_name(const string&in character);`
6. `string ui_join(const string[]&in parts);`

## Returns:
1. The number of characters as the user perceives them, so that a letter with its accent or an emoji with its skin tone is one character.
2. The offset in bytes of the character with this index, or the length of the text if it has fewer characters.
3. The offset in bytes of the character behind the one at the given offset.
4. The offset in bytes of the character before the given offset.
5. How to speak a single character, such as "Comma" or "Capital A".
6. The parts that aren't empty, separated by commas, for speech.
