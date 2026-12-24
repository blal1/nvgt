# intro
Plays the open sound and speaks the intro text, followed by the focused item if there is one.

`void menu::intro();`

## Remarks:
You rarely need to call this. Unless `automatic_intro` is false, `monitor` does it for you the first time.

If you do call it yourself before the first call to `monitor`, set `automatic_intro` to false, otherwise the intro is heard twice.

If `intro_text` is empty, the list itself is announced instead, and the open sound isn't played.
