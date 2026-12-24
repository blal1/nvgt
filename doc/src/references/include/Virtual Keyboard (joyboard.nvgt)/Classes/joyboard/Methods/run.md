# run
Show the keyboard and wait until the player confirms or cancels.

`string joyboard::run(const string&in title = "", const string&in default_text = "");`

## Arguments:
* `const string&in title = ""`: Spoken once when the keyboard appears.
* `const string&in default_text = ""`: Text that the player can edit.

## Returns:
`string`: The typed text, or an empty string if the player cancelled.
