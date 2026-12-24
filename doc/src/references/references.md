# API References
This section describes the classes, functions and constants that you can use in a script. It is meant for looking things up. If you are learning NVGT, begin with the tutorials and the user manual, which explain how the parts work together.

It has 3 parts:

* The builtin script API is available in every script without any preparation.
* The bundled includes are scripts that come with NVGT, such as menus and audio forms. To use one, write a line like `#include "form.nvgt"` at the top of your script.
* The plugins are libraries that add features which most games don't need, such as databases. To use one, write a line like `#pragma plugin nvgt_sqlite` at the top of your script. A game that uses a plugin must be distributed with its library.

Most pages have the same layout: what the item does, how it is declared, its arguments, what it returns, remarks, and an example.

In a declaration, an equals sign after an argument shows its default value, so you can leave that argument out. The words const and &in tell you that a function only reads the argument, while &out means that it stores a result in the variable that you give. If something has several versions, they are numbered, and each list of arguments says which version it belongs to.

The objects of the includes and plugins aren't protected against use by several threads at once unless their page says so. Use each of them in one thread, or protect them with a mutex. Everything that has to do with the window, the keyboard or a touch screen, such as menus and forms, belongs in the main thread.
