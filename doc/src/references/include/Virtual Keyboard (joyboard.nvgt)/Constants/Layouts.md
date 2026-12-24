# Layouts
Each layout has a constant holding its rows of keys, to assign to the `layout` property of a `joyboard`, and a number to pass to `joyboard_run`.

* JOYBOARD_QWERTY and JOYBOARD_LAYOUT_QWERTY: the usual English layout, with the most common punctuation.
* JOYBOARD_NUMPAD and JOYBOARD_LAYOUT_NUMPAD: digits and a period.
* JOYBOARD_ALPHABET and JOYBOARD_LAYOUT_ALPHABET: letters in alphabetical order.
* JOYBOARD_AZERTY and JOYBOARD_LAYOUT_AZERTY: French, with a row of accented letters.
* JOYBOARD_QWERTZ and JOYBOARD_LAYOUT_QWERTZ: German.
* JOYBOARD_DVORAK and JOYBOARD_LAYOUT_DVORAK: Dvorak.
* JOYBOARD_COLEMAK and JOYBOARD_LAYOUT_COLEMAK: Colemak.
* JOYBOARD_QWERTY_FULL and JOYBOARD_LAYOUT_QWERTY_FULL: a full US keyboard with all of its punctuation.
* JOYBOARD_FREQUENCY and JOYBOARD_LAYOUT_FREQUENCY: the most common English letters first.

## Remarks:
The rows have the type `const string[][]`, and the numbers the type `const int`. To change a built-in layout, assign it to the `layout` property first and change it there.
