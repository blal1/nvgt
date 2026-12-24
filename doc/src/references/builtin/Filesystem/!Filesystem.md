# Filesystem
The functions and properties in this section let you check whether a file or a directory exists, list, copy, move and delete them, and find the places where a game should store its data.

To read and write the contents of files, use the file class, or the file_get_contents and file_put_contents functions for small files.

A path can be absolute, such as `C:/games/sounds`, or relative, such as `sounds/door.ogg`. A relative path starts from the current directory, which is the folder of the game when it starts. Always write paths with slashes (/), which work on every platform, and remember that Linux makes a difference between `Door.ogg` and `door.ogg`, while Windows doesn't.

Do not store the settings or the saves of the player in the folder of the game: it often can't be written once the game is installed. Use `DIRECTORY_PREFERENCES()`, which returns a folder made for this and creates it if needed.

When a path contains something that comes from the player or from the network, such as the name of a save, check it before you use it. A name such as `../../something` would otherwise reach files outside of the folder you intended.
