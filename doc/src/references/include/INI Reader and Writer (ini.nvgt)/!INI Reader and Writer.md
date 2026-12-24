# INI Reader and Writer
This include provides the `ini` class, which reads and writes INI files. This is a simple text format for configuration that people can edit with any text editor.

The order of sections and keys is kept when a file is loaded and saved again. Comments, blank lines and the spaces around keys and values are not, so they disappear from a file that somebody wrote by hand once your program saves it.
