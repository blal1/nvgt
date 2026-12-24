# clear_compiled_basename.nvgt
This include solves a small problem with the compiled_basename pragma, one that most projects never have.

Suppose that your project has a file called config.nvgt which contains `#pragma compiled_basename my_game`, so that your game is always compiled to that name. You also have a second program, such as a map editor, that includes the same config.nvgt. The editor now gets compiled to the name of your game as well. A pragma in the editor's main file doesn't help, because the pragmas of a file are evaluated before those of the files it includes, so the one in config.nvgt wins.

Include this file after your configuration file to remove the name again. The program is then named after its main script, as if the pragma had never been there.

## Example
```NVGT
// map_editor.nvgt
#include "config.nvgt" // Contains #pragma compiled_basename my_game
#include "clear_compiled_basename.nvgt"

void main() {
	alert("Map editor", "This program is compiled as map_editor.");
}
```
