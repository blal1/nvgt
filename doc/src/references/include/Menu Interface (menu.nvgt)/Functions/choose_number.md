# choose_number
Lets the user choose a number from a menu.

`int choose_number(const string&in intro, int low, int high, int current);`

## Arguments:
* const string&in intro: the text to speak first.
* int low: the lowest number.
* int high: the highest number.
* int current: the number to start on. It's adjusted if it's outside of the range.

## Returns:
int: the chosen number, or -1 if the user pressed escape.

## Remarks:
Because -1 stands for escape, avoid ranges that include it. Every number is an item of the menu, so this is meant for ranges of up to a few hundred.

## Example
```NVGT
#include "menu.nvgt"

void main() {
	show_window("Players");
	int players = choose_number("How many players?", 2, 8, 4);
	if (players > -1) alert("Players", players + " players will take part.");
}
```
