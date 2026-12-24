# create_link
Creates a link and adds it to the form.

`int audio_form::create_link(string caption, string url);`

## Arguments:
* string caption: the label of the link. An ampersand (`&`) before a letter or digit makes alt plus that character a shortcut that focuses the link.
* string url: the address to open.

## Returns:
int: the control index of the new link, or -1 if there was an error. To get error information, see `audio_form::get_last_error();`.

## Remarks:
When the user presses space on the link, the form opens the address with `urlopen` and says so. Enter currently doesn't activate links.

The address is checked at that moment. It can have any scheme (`https:`, `mailto:`, `file:` and so on), or be a bare host name such as `nvgt.dev`, optionally with a port and a path. If the address is empty or invalid or can't be opened, the user hears a message about it.

`is_pressed` doesn't work with links. If your program must know or decide what happens, use a button and call `urlopen` yourself.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Links");
	audio_form f;
	f.create_window("About this game", false);
	int site = f.create_link("NVGT web &site", "https://nvgt.dev");
	int close = f.create_button("Close", true, true);
	f.focus(site);
	while (!f.is_pressed(close)) {
		wait(5);
		f.monitor();
	}
}
```
